#pragma once
#include "gl_loader.h"
#include "shaders.h"
#include "json_mini.h"
#include <vector>
#include <array>
#include <random>
#include <cmath>
#include <algorithm>

struct Particle {
    float x, y, vx, vy, age, life, size, rot, spin, r, g, b, ph;
    int mon;
};

struct MonRectF { float x0, y0, x1, y1; };

struct ParticleSystem {
    static constexpr int CAP = 4000;
    enum Kind {
        SAKURA=0, SPARKLES=1, FIREFLIES=2, SNOW=3, BUBBLES=4, COMET=5, GALAXY=6, LIGHTNING=7,
        RING=8, HEARTS=9, CONFETTI=10, EMBERS=11, PIXELS=12, STARS=13, LEAVES=14, RAIN=15,
        BUTTERFLIES=16, GLITCH=17, FEATHERS=18, MATRIX=19, HALO=20
    };

    GLuint prog = 0, vao = 0, qb = 0, ib = 0;
    GLint uView=-1, uKind=-1, uC2=-1, uBright=-1, uTime=-1, uWidth=-1;
    std::vector<Particle> ps;
    std::vector<float> inst;
    float t = 0.0f;
    std::mt19937 rng{std::random_device{}()};
    std::vector<MonRectF> bounds;
    bool clip = false;
    int mon = 0;

    float urand(float a = 0.0f, float b = 1.0f) {
        std::uniform_real_distribution<float> d(a, b);
        return d(rng);
    }
    float nrand(float m = 0.0f, float s = 1.0f) {
        std::normal_distribution<float> d(m, s);
        return d(rng);
    }

    static GLuint compile(GLenum kind, const char* src) {
        GLuint s = G.CreateShader(kind);
        G.ShaderSource(s, 1, &src, nullptr);
        G.CompileShader(s);
        return s;
    }

    void init() {
        GLuint vs = compile(GL_VERTEX_SHADER, PARTICLE_VS);
        GLuint fs = compile(GL_FRAGMENT_SHADER, PARTICLE_FS);
        prog = G.CreateProgram();
        G.AttachShader(prog, vs);
        G.AttachShader(prog, fs);
        G.LinkProgram(prog);
        G.DeleteShader(vs);
        G.DeleteShader(fs);
        uView   = G.GetUniformLocation(prog, "uView");
        uKind   = G.GetUniformLocation(prog, "uKind");
        uC2     = G.GetUniformLocation(prog, "uC2");
        uBright = G.GetUniformLocation(prog, "uBright");
        uTime   = G.GetUniformLocation(prog, "uTime");
        uWidth  = G.GetUniformLocation(prog, "uWidth");

        G.GenVertexArrays(1, &vao);
        G.BindVertexArray(vao);
        float quad[8] = {-1,-1, 1,-1, -1,1, 1,1};
        G.GenBuffers(1, &qb);
        G.BindBuffer(GL_ARRAY_BUFFER, qb);
        G.BufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
        G.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
        G.EnableVertexAttribArray(0);

        G.GenBuffers(1, &ib);
        G.BindBuffer(GL_ARRAY_BUFFER, ib);
        G.BufferData(GL_ARRAY_BUFFER, CAP * 32, nullptr, GL_STREAM_DRAW);
        G.VertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 32, (void*)0);
        G.EnableVertexAttribArray(1);
        G.VertexAttribDivisor(1, 1);
        G.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 32, (void*)16);
        G.EnableVertexAttribArray(2);
        G.VertexAttribDivisor(2, 1);
        G.BindVertexArray(0);
        ps.reserve(CAP);
        inst.reserve(CAP * 8);
    }

    void clear() { ps.clear(); }

    void emit(int kind, float x0, float y0, float x1, float y1, int count, const JVal& p,
              const std::vector<std::array<float,3>>& colors, bool burst = false) {
        if (colors.empty()) return;
        if (kind == LIGHTNING) {
            for (int i = 0; i < count; ++i) bolt(x1, y1, p, colors);
            return;
        }
        int avail = CAP - (int)ps.size();
        count = std::min(count, avail);
        if (count <= 0) return;

        float size = (float)p.num("p_size", 14.0);
        float life = (float)p.num("p_life", 3.0);
        float spin = (float)p.num("p_spin", 2.0);
        float spread = size * (kind == COMET ? 0.15f : 0.4f);
        float mvx = x1 - x0, mvy = y1 - y0;

        for (int i = 0; i < count; ++i) {
            Particle q{};
            float u = burst ? 0.0f : urand();
            q.x = x0 + mvx * u + nrand(0, spread);
            q.y = y0 + mvy * u + nrand(0, spread);
            q.mon = mon;
            if (burst) {
                float ang = urand(0, 6.2831853f), sp = urand(80, 260);
                q.vx = std::cos(ang) * sp; q.vy = std::sin(ang) * sp;
            } else if (kind == SAKURA) {
                q.vx = mvx * 2.0f + nrand(0, 30); q.vy = mvy * 2.0f + nrand(0, 30) - 20.0f;
            } else if (kind == COMET) {
                q.vx = nrand(0, 6); q.vy = nrand(0, 6);
            } else if (kind == GALAXY) {
                q.vx = urand(0, 6.2831853f); q.vy = std::fabs(nrand(0, size * 7.0f)) + 10.0f;
            } else if (kind == BUBBLES || kind == HEARTS || kind == LEAVES) {
                q.vx = mvx * 0.6f + nrand(0, 25); q.vy = mvy * 0.6f + nrand(0, 25);
            } else if (kind == CONFETTI) {
                float ang = urand(0, 6.2831853f), sp = urand(60, 220);
                q.vx = mvx * 1.5f + std::cos(ang) * sp; q.vy = mvy * 1.5f + std::sin(ang) * sp - 120.0f;
            } else if (kind == RAIN) {
                q.vx = nrand(30, 15); q.vy = urand(250, 450);
            } else if (kind == BUTTERFLIES) {
                float ang = urand(0, 6.2831853f), sp = urand(35, 95);
                q.vx = mvx * 0.5f + std::cos(ang) * sp; q.vy = mvy * 0.5f + std::sin(ang) * sp - 25.0f;
            } else if (kind == GLITCH) { // PRISM shards
                q.vx = mvx * 0.8f + nrand(0, 35); q.vy = mvy * 0.8f + nrand(0, 35);
            } else if (kind == FEATHERS) {
                q.vx = mvx * 0.5f + nrand(0, 22); q.vy = mvy * 0.5f + nrand(0, 15) - 10.0f;
            } else if (kind == MATRIX) { // ARCANE rings: stay near spawn, spin gently
                q.vx = mvx * 0.15f + nrand(0, 8); q.vy = mvy * 0.15f + nrand(0, 8);
            } else if (kind == HALO) {
                q.vx = urand(0, 6.2831853f); // orbit angle
                q.vy = size * urand(2.2f, 4.2f); // orbit radius
            } else {
                q.vx = mvx + nrand(0, 45); q.vy = mvy + nrand(0, 45);
            }
            q.age = 0.0f;
            q.life = life * urand(0.6f, 1.3f);
            q.size = size * urand(0.55f, 1.35f);
            q.rot = urand(0, 6.2831853f);
            q.spin = nrand(0, spin);
            q.ph = urand(0, 6.2831853f);
            auto& c = colors[rng() % colors.size()];
            q.r = c[0]; q.g = c[1]; q.b = c[2];
            ps.push_back(q);
        }
    }

    void bolt(float x, float y, const JVal& p, const std::vector<std::array<float,3>>& colors) {
        float length = (float)p.num("p_size", 14.0) * urand(7, 14);
        float ang = urand(0, 6.2831853f);
        auto& col = colors[rng() % colors.size()];
        float life = (float)p.num("p_life", 0.25) * urand(0.7f, 1.3f);

        auto make = [&](float x0, float y0, float x1, float y1, int depth, float rough) {
            std::vector<std::pair<float,float>> pts = {{x0,y0},{x1,y1}};
            for (int d = 0; d < depth; ++d) {
                std::vector<std::pair<float,float>> out;
                out.push_back(pts[0]);
                for (size_t i = 0; i + 1 < pts.size(); ++i) {
                    float ax = pts[i].first, ay = pts[i].second;
                    float bx = pts[i+1].first, by = pts[i+1].second;
                    float mx = (ax+bx)*0.5f, my = (ay+by)*0.5f;
                    float dx = bx-ax, dy = by-ay;
                    float dist = std::hypot(dx, dy); if (dist < 1e-4f) dist = 1.0f;
                    float off = nrand(0, dist * rough);
                    out.push_back({mx - dy/dist*off, my + dx/dist*off});
                    out.push_back({bx, by});
                }
                pts = std::move(out);
            }
            return pts;
        };

        auto addSegs = [&](const std::vector<std::pair<float,float>>& pts) {
            for (size_t i = 0; i + 1 < pts.size() && (int)ps.size() < CAP; ++i) {
                float ax = pts[i].first, ay = pts[i].second;
                float bx = pts[i+1].first, by = pts[i+1].second;
                float d = std::hypot(bx-ax, by-ay);
                Particle q{};
                q.x = (ax+bx)*0.5f; q.y = (ay+by)*0.5f;
                q.life = life; q.size = d*0.5f + 1.0f;
                q.rot = std::atan2(by-ay, bx-ax);
                q.r = col[0]; q.g = col[1]; q.b = col[2];
                q.ph = urand(0, 6.2831853f); q.mon = mon;
                ps.push_back(q);
            }
        };

        auto mainPts = make(x, y, x + std::cos(ang)*length, y + std::sin(ang)*length, 4, 0.22f);
        addSegs(mainPts);
        if (urand() < 0.6f && mainPts.size() > 6) {
            size_t idx = 3 + (rng() % (mainPts.size() - 6));
            float bx = mainPts[idx].first, by = mainPts[idx].second;
            float ba = ang + (urand() < 0.5f ? -1.0f : 1.0f) * urand(0.4f, 0.9f);
            addSegs(make(bx, by, bx + std::cos(ba)*length*0.5f, by + std::sin(ba)*length*0.5f, 3, 0.25f));
        }
    }

    void ring(float x, float y, const JVal& p, std::array<float,3> c) {
        if ((int)ps.size() + 2 > CAP) return;
        float size = (float)p.num("ring_size", 46.0);
        Particle a{}; a.x=x; a.y=y; a.age=0.0f; a.life=0.55f; a.size=size; a.r=c[0]; a.g=c[1]; a.b=c[2]; a.mon=mon;
        Particle b{}; b.x=x; b.y=y; b.age=-0.08f; b.life=0.70f; b.size=size*1.5f; b.r=c[0]; b.g=c[1]; b.b=c[2]; b.mon=mon;
        ps.push_back(a); ps.push_back(b);
    }

    void firework(float x, float y, const JVal& p, const std::vector<std::array<float,3>>& colors) {
        if (colors.empty()) return;
        int n = std::min(36, CAP - (int)ps.size());
        float sz = (float)p.num("p_size", 9.0);
        for (int i = 0; i < n; ++i) {
            Particle q{};
            float ang = (6.2831853f * i / std::max(1, n)) + nrand(0, 0.12f);
            float sp = urand(120, 320);
            q.x = x; q.y = y; q.vx = std::cos(ang) * sp; q.vy = std::sin(ang) * sp - 40.0f;
            q.age = 0.0f; q.life = urand(0.55f, 1.15f); q.size = sz * urand(0.6f, 1.25f);
            q.rot = ang; q.spin = 0.0f; q.ph = urand(0, 6.2831853f); q.mon = mon;
            auto& c = colors[rng() % colors.size()];
            q.r = c[0]; q.g = c[1]; q.b = c[2];
            ps.push_back(q);
        }
    }

    void update(int kind, float dt, const JVal& p, float cx = 0.0f, float cy = 0.0f) {
        t += dt;
        if (ps.empty()) return;
        float g = (float)p.num("gravity", 60.0);
        float galSp = (float)p.num("p_spin", 2.0) * 90.0f;
        float drag = 2.5f;
        if (kind == SAKURA || kind == HEARTS || kind == LEAVES) drag = 1.6f;
        else if (kind == SNOW) drag = 2.0f;
        else if (kind == FIREFLIES) drag = 1.4f;
        else if (kind == BUBBLES) drag = 1.8f;
        else if (kind == COMET) drag = 6.0f;
        else if (kind == CONFETTI) drag = 2.2f;
        else if (kind == EMBERS) drag = 1.2f;
        else if (kind == RAIN) drag = 0.2f;
        else if (kind == PIXELS || kind == GLITCH) drag = 3.5f;
        else if (kind == BUTTERFLIES) drag = 1.5f;
        else if (kind == FEATHERS) drag = 2.4f;
        else if (kind == MATRIX) drag = 0.15f;
        float kdrag = std::exp(-drag * dt);

        size_t w = 0;
        for (size_t i = 0; i < ps.size(); ++i) {
            Particle& q = ps[i];
            q.age += dt;
            if (kind == GALAXY) {
                q.vx += galSp / std::max(q.vy, 8.0f) * dt;
                q.vy += 10.0f * dt;
                q.x = cx + std::cos(q.vx) * q.vy;
                q.y = cy + std::sin(q.vx) * q.vy * 0.85f;
            } else if (kind == HALO) {
                float sp = std::max(0.8f, (float)p.num("p_spin", 2.8));
                q.vx += sp * dt;
                float tilt = 0.55f + 0.35f * std::sin(q.ph);
                q.x = cx + std::cos(q.vx) * q.vy;
                q.y = cy + std::sin(q.vx) * q.vy * tilt;
            } else if (kind != LIGHTNING && kind != RING) {
                if (kind == SAKURA) q.vx += std::sin(q.age * 2.2f + q.ph) * 60.0f * dt;
                else if (kind == SNOW) q.vx += std::sin(q.age * 1.6f + q.ph) * 30.0f * dt;
                else if (kind == FIREFLIES) { q.vx += nrand(0, 260) * dt; q.vy += nrand(0, 260) * dt; }
                else if (kind == BUBBLES) q.vx += std::sin(q.age * 3.0f + q.ph) * 40.0f * dt;
                else if (kind == HEARTS || kind == LEAVES) q.vx += std::sin(q.age * 2.0f + q.ph) * 50.0f * dt;
                else if (kind == CONFETTI) q.vx += std::sin(q.age * 4.0f + q.ph) * 120.0f * dt;
                else if (kind == EMBERS) q.vx += nrand(0, 300) * dt;
                else if (kind == BUTTERFLIES) {
                    q.vx += std::sin(q.age * 5.0f + q.ph) * 110.0f * dt;
                    q.vy += std::cos(q.age * 4.2f + q.ph) * 70.0f * dt;
                } else if (kind == FEATHERS) {
                    q.vx += std::sin(q.age * 2.5f + q.ph) * 95.0f * dt;
                }
                q.vy += g * dt;
                q.vx *= kdrag; q.vy *= kdrag;
                q.x += q.vx * dt; q.y += q.vy * dt;
            }
            q.rot += q.spin * dt;
            if (kind == RAIN) q.rot = std::atan2(q.vy, q.vx);
            else if (kind == HEARTS) q.rot = std::sin(q.age * 2.0f + q.ph) * 0.35f;
            else if (kind == BUTTERFLIES) q.rot = std::atan2(q.vy, q.vx) + 1.5708f;
            else if (kind == FEATHERS) q.rot = std::sin(q.age * 2.5f + q.ph) * 0.6f;

            bool alive = q.age < q.life;
            if (alive && clip && !bounds.empty() && q.mon >= 0 && q.mon < (int)bounds.size()) {
                const auto& b = bounds[q.mon];
                alive = (q.x >= b.x0 && q.x < b.x1 && q.y >= b.y0 && q.y < b.y1);
            }
            if (alive) {
                if (w != i) ps[w] = q;
                ++w;
            }
        }
        ps.resize(w);
    }

    void draw(int kind, int vw, int vh, const JVal& p, std::array<float,3> c2) {
        if (ps.empty()) return;
        float twk = (float)p.num("p_twinkle", kind == FIREFLIES ? 3.0 : (kind == STARS ? 8.0 : 14.0));
        inst.resize(ps.size() * 8);
        for (size_t i = 0; i < ps.size(); ++i) {
            const Particle& q = ps[i];
            float u = std::clamp(q.age / q.life, 0.0f, 1.0f);
            float sz = q.size;
            float fi = std::clamp(u / 0.06f, 0.0f, 1.0f);
            float alpha = 1.0f;
            if (kind == SAKURA) alpha = fi * std::clamp((1.0f - u) / 0.35f, 0.0f, 1.0f) * 0.95f;
            else if (kind == SPARKLES || kind == GALAXY) {
                float tw = 0.55f + 0.45f * std::sin(q.age * twk + q.ph);
                alpha = fi * std::clamp((1.0f - u) / 0.5f, 0.0f, 1.0f) * tw;
            } else if (kind == FIREFLIES) {
                float s = std::sin(q.age * twk * 0.5f + q.ph);
                alpha = std::clamp(u / 0.15f, 0.0f, 1.0f) * std::clamp((1.0f - u) / 0.3f, 0.0f, 1.0f) * (0.25f + 0.75f * s * s);
            } else if (kind == SNOW) {
                alpha = std::clamp(u / 0.1f, 0.0f, 1.0f) * std::clamp((1.0f - u) / 0.3f, 0.0f, 1.0f) * 0.9f;
            } else if (kind == BUBBLES) {
                float pop = std::clamp((u - 0.9f) / 0.1f, 0.0f, 1.0f);
                alpha = std::clamp(u / 0.1f, 0.0f, 1.0f) * (1.0f - pop);
                sz *= 1.0f + pop * 0.35f;
            } else if (kind == COMET) {
                alpha = std::pow(1.0f - u, 1.5f); sz *= 1.0f - u * 0.7f;
            } else if (kind == LIGHTNING) {
                alpha = (1.0f - u) * urand(0.55f, 1.0f);
            } else if (kind == HEARTS || kind == LEAVES || kind == CONFETTI || kind == PIXELS || kind == RAIN) {
                alpha = fi * std::clamp((1.0f - u) / 0.3f, 0.0f, 1.0f) * 0.95f;
                if (kind == CONFETTI) sz *= 0.35f + 0.65f * std::fabs(std::cos(q.age * 6.0f + q.ph));
            } else if (kind == EMBERS) {
                alpha = fi * std::clamp((1.0f - u) / 0.5f, 0.0f, 1.0f) * urand(0.5f, 1.0f);
                sz *= 1.0f - u * 0.6f;
            } else if (kind == STARS || kind == HALO) {
                float tw = 0.6f + 0.4f * std::sin(q.age * twk + q.ph);
                alpha = fi * std::clamp((1.0f - u) / 0.4f, 0.0f, 1.0f) * tw;
            } else if (kind == BUTTERFLIES || kind == FEATHERS) {
                alpha = fi * std::clamp((1.0f - u) / 0.35f, 0.0f, 1.0f) * 0.95f;
            } else if (kind == GLITCH) { // PRISM
                float tw = 0.72f + 0.28f * std::sin(q.age * twk + q.ph);
                alpha = fi * std::clamp((1.0f - u) / 0.4f, 0.0f, 1.0f) * tw;
            } else if (kind == MATRIX) { // ARCANE
                alpha = fi * std::clamp((1.0f - u) / 0.45f, 0.0f, 1.0f) * 0.95f;
                sz *= 0.65f + u * 0.55f;
            } else { // RING
                alpha = q.age < 0.0f ? 0.0f : (1.0f - u) * (1.0f - u);
                sz *= 0.25f + u * 0.9f;
            }
            float* o = &inst[i * 8];
            o[0] = q.x; o[1] = q.y; o[2] = sz; o[3] = q.rot;
            o[4] = q.r; o[5] = q.g; o[6] = q.b; o[7] = alpha;
        }
        G.UseProgram(prog);
        G.Uniform2f(uView, (float)vw, (float)vh);
        G.Uniform1i(uKind, kind);
        G.Uniform3f(uC2, c2[0], c2[1], c2[2]);
        G.Uniform1f(uBright, (float)p.num("brightness", 1.0));
        G.Uniform1f(uTime, t);
        G.Uniform1f(uWidth, (float)p.num("p_width", kind == RAIN ? 2.2 : 7.0));
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        G.BindVertexArray(vao);
        G.BindBuffer(GL_ARRAY_BUFFER, ib);
        G.BufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(inst.size() * sizeof(float)), inst.data());
        G.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)ps.size());
        G.BindVertexArray(0);
        glDisable(GL_BLEND);
    }
};
