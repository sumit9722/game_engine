#pragma once
#include "Framebuffer.h"
#include "Math.h"
#include <cmath>
#include <algorithm>
#include <immintrin.h>

class Rasterizer {
public:
    static void drawLine(int x0, int y0, int x1, int y1, Framebuffer& fb, uint32_t color) {
        bool steep = false;
        
        if (std::abs(x0 - x1) < std::abs(y0 - y1)) {
            std::swap(x0, y0);
            std::swap(x1, y1);
            steep = true;
        }
        
        if (x0 > x1) {
            std::swap(x0, x1);
            std::swap(y0, y1);
        }

        int dx = x1 - x0;
        int dy = y1 - y0;
        
        int derror2 = std::abs(dy) * 2;
        int error2 = 0;
        int y = y0;
        
        const int ystep = (y1 > y0) ? 1 : -1;

        for (int x = x0; x <= x1; x++) {
            if (steep) {
                fb.setPixel(y, x, color, 1.0f);
            } else {
                fb.setPixel(x, y, color, 1.0f);
            }
            
            error2 += derror2;
            if (error2 > dx) {
                y += ystep;
                error2 -= dx * 2;
            }
        }
    }

    static Vec3f barycentric(Vec3f A, Vec3f B, Vec3f C, Vec3f P) {
        Vec3f s[2];
        for (int i = 2; i--; ) {
            s[i].x = C.x - A.x;
            s[i].y = B.x - A.x;
            s[i].z = A.x - P.x;
        }
        
        Vec3f u = s[0].cross(s[1]);
        
        if (std::abs(u.z) > 1e-2) 
            return Vec3f(1.f - (u.x + u.y) / u.z, u.y / u.z, u.x / u.z);
        
        return Vec3f(-1, 1, 1);
    }

    static void drawTriangle(Vec3f t0, Vec3f t1, Vec3f t2, Framebuffer& fb, uint32_t color) {
        float minX = std::max(0.0f, std::min({t0.x, t1.x, t2.x}));
        float minY = std::max(0.0f, std::min({t0.y, t1.y, t2.y}));
        float maxX = std::min((float)fb.getWidth() - 1, std::max({t0.x, t1.x, t2.x}));
        float maxY = std::min((float)fb.getHeight() - 1, std::max({t0.y, t1.y, t2.y}));

        Vec3f P;
        for (P.x = minX; P.x <= maxX; P.x++) {
            for (P.y = minY; P.y <= maxY; P.y++) {
                
                Vec3f bc_screen = barycentric(t0, t1, t2, P);
                
                if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0) continue;

                P.z = 0;
                P.z += t0.z * bc_screen.x;
                P.z += t1.z * bc_screen.y;
                P.z += t2.z * bc_screen.z;

                fb.setPixel(P.x, P.y, color, P.z);
            }
        }
    }

    static void drawTriangleTiled(Vec3f t0, Vec3f t1, Vec3f t2, Framebuffer& fb, uint32_t color, int tileMinX, int tileMaxX, int tileMinY, int tileMaxY) {
        
        float minX = std::max(0.0f, std::min({t0.x, t1.x, t2.x}));
        float minY = std::max(0.0f, std::min({t0.y, t1.y, t2.y}));
        float maxX = std::min((float)fb.getWidth() - 1, std::max({t0.x, t1.x, t2.x}));
        float maxY = std::min((float)fb.getHeight() - 1, std::max({t0.y, t1.y, t2.y}));

        int startX = std::max((int)minX, tileMinX);
        int endX = std::min((int)maxX, tileMaxX);
        int startY = std::max((int)minY, tileMinY);
        int endY = std::min((int)maxY, tileMaxY);

        if (startX > endX || startY > endY) return;

        Vec3f P;
        for (P.x = startX; P.x <= endX; P.x++) {
            for (P.y = startY; P.y <= endY; P.y++) {
                
                Vec3f bc_screen = barycentric(t0, t1, t2, P);
                if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0) continue;

                P.z = 0;
                P.z += t0.z * bc_screen.x;
                P.z += t1.z * bc_screen.y;
                P.z += t2.z * bc_screen.z;

                fb.setPixel(P.x, P.y, color, P.z); 
            }
        }
    }

    static void drawTriangleSIMD(Vec3f t0, Vec3f t1, Vec3f t2, Framebuffer& fb, uint32_t color, int tileMinX, int tileMaxX, int tileMinY, int tileMaxY) {
        float minX = std::max(0.0f, std::min({t0.x, t1.x, t2.x}));
        float minY = std::max(0.0f, std::min({t0.y, t1.y, t2.y}));
        float maxX = std::min((float)fb.getWidth() - 1, std::max({t0.x, t1.x, t2.x}));
        float maxY = std::min((float)fb.getHeight() - 1, std::max({t0.y, t1.y, t2.y}));

        int startX = std::max((int)minX, tileMinX);
        int endX = std::min((int)maxX, tileMaxX);
        int startY = std::max((int)minY, tileMinY);
        int endY = std::min((int)maxY, tileMaxY);

        if (startX > endX || startY > endY) return;

        float cx = t2.x - t0.x;
        float bx = t1.x - t0.x;
        float cy = t2.y - t0.y;
        float by = t1.y - t0.y;
        
        float Z = cx * by - bx * cy;
        if (std::abs(Z) < 1e-2f) return;

        float inv_Z = 1.0f / Z;
        
        __m256 v_cx = _mm256_set1_ps(cx);
        __m256 v_bx = _mm256_set1_ps(bx);
        __m256 v_cy = _mm256_set1_ps(cy);
        __m256 v_by = _mm256_set1_ps(by);
        __m256 v_invZ = _mm256_set1_ps(inv_Z);
        __m256 v_t0x = _mm256_set1_ps(t0.x);
        __m256 v_t0y = _mm256_set1_ps(t0.y);
        
        __m256 v_t0z = _mm256_set1_ps(t0.z);
        __m256 v_t1z = _mm256_set1_ps(t1.z);
        __m256 v_t2z = _mm256_set1_ps(t2.z);
        
        __m256 v_zero = _mm256_setzero_ps();
        __m256 v_one = _mm256_set1_ps(1.0f);
        __m256 v_endX = _mm256_set1_ps((float)endX);
        __m256i v_color = _mm256_set1_epi32(color);
        
        for (int y = startY; y <= endY; ++y) {
            __m256 v_P_y = _mm256_set1_ps((float)y);
            __m256 v_py = _mm256_sub_ps(v_t0y, v_P_y);
            
            int yOffset = y * fb.getWidth();
            
            for (int x = startX; x <= endX; x += 8) {
                __m256 v_P_x = _mm256_set_ps((float)(x+7), (float)(x+6), (float)(x+5), (float)(x+4), 
                                             (float)(x+3), (float)(x+2), (float)(x+1), (float)x);
                
                __m256 valid_x_mask = _mm256_cmp_ps(v_P_x, v_endX, _CMP_LE_OQ);
                __m256 v_px = _mm256_sub_ps(v_t0x, v_P_x);
                
                __m256 u_x = _mm256_sub_ps(_mm256_mul_ps(v_bx, v_py), _mm256_mul_ps(v_px, v_by));
                __m256 u_y = _mm256_sub_ps(_mm256_mul_ps(v_px, v_cy), _mm256_mul_ps(v_cx, v_py));
                
                __m256 alpha = _mm256_sub_ps(v_one, _mm256_mul_ps(_mm256_add_ps(u_x, u_y), v_invZ));
                __m256 beta = _mm256_mul_ps(u_y, v_invZ);
                __m256 gamma = _mm256_mul_ps(u_x, v_invZ);
                
                __m256 mask = _mm256_and_ps(_mm256_cmp_ps(alpha, v_zero, _CMP_GE_OQ),
                              _mm256_and_ps(_mm256_cmp_ps(beta, v_zero, _CMP_GE_OQ),
                                            _mm256_cmp_ps(gamma, v_zero, _CMP_GE_OQ)));
                
                mask = _mm256_and_ps(mask, valid_x_mask);
                
                if (_mm256_movemask_ps(mask) == 0) continue;
                
                __m256 P_z = _mm256_add_ps(
                                _mm256_mul_ps(v_t0z, alpha),
                                _mm256_add_ps(
                                    _mm256_mul_ps(v_t1z, beta),
                                    _mm256_mul_ps(v_t2z, gamma)
                                )
                             );
                             
                int index = yOffset + x;
                __m256 z_old = _mm256_loadu_ps(fb.getZBuffer() + index);
                
                __m256 z_mask = _mm256_cmp_ps(P_z, z_old, _CMP_GT_OQ);
                __m256 final_mask = _mm256_and_ps(mask, z_mask);
                
                if (_mm256_movemask_ps(final_mask) == 0) continue;
                
                __m256 z_updated = _mm256_blendv_ps(z_old, P_z, final_mask);
                _mm256_storeu_ps(fb.getZBuffer() + index, z_updated);
                
                __m256i color_old = _mm256_loadu_si256((__m256i*)(fb.getPixels() + index));
                __m256i final_mask_i = _mm256_castps_si256(final_mask);
                __m256i color_updated = _mm256_blendv_epi8(color_old, v_color, final_mask_i);
                _mm256_storeu_si256((__m256i*)(fb.getPixels() + index), color_updated);
            }
        }
    }
};
