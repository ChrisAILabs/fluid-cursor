#pragma once

// Exact GLSL 330 Core shaders for Fluid Cursor (fluid, water ripples, particles, click rings)
static const char* SHADER_V_HDR = "#version 330 core\n#define attribute in\n#define varying out\n";
static const char* SHADER_F_HDR = "#version 330 core\n#define varying in\n#define texture2D texture\n#define gl_FragColor fragColor\nout vec4 fragColor;\n";

static const char* SHADER_VERT = R"GLSL(
attribute vec2 aPosition;
varying vec2 vUv, vL, vR, vT, vB;
uniform vec2 texelSize;
void main() {
  vUv = aPosition * 0.5 + 0.5;
  vL = vUv - vec2(texelSize.x, 0.0); vR = vUv + vec2(texelSize.x, 0.0);
  vT = vUv + vec2(0.0, texelSize.y); vB = vUv - vec2(0.0, texelSize.y);
  gl_Position = vec4(aPosition, 0.0, 1.0);
}
)GLSL";

static const char* SHADER_MON_GLSL = R"GLSL(
uniform vec4 uMon[6]; uniform int uMonN; uniform int uClip;
int monId(vec2 q) {
  for (int i = 0; i < uMonN; i++)
    if (q.x >= uMon[i].x && q.x < uMon[i].z && q.y >= uMon[i].y && q.y < uMon[i].w) return i;
  return -1;
}
)GLSL";

static const char* SHADER_SPLAT = R"GLSL(
varying vec2 vUv;
uniform sampler2D uTarget; uniform float aspectRatio; uniform vec3 color; uniform vec2 point; uniform float radius;
void main() {
  vec2 p = vUv - point; p.x *= aspectRatio;
  vec3 splat = exp(-dot(p, p) / radius) * color;
  if (uClip == 1 && monId(vUv) != monId(point)) splat = vec3(0.0);
  vec4 base = texture2D(uTarget, vUv);
  gl_FragColor = vec4(base.xyz + splat, 1.0);
}
)GLSL";

static const char* SHADER_ADVECT = R"GLSL(
varying vec2 vUv;
uniform sampler2D uVelocity; uniform sampler2D uSource; uniform vec2 texelSize; uniform float dt; uniform float dissipation;
void main() {
  vec2 coord = vUv - dt * texture2D(uVelocity, vUv).xy * texelSize;
  if (uClip == 1) {
    int m = monId(vUv);
    if (m < 0) { gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0); return; }
    vec4 b = uMon[m];
    coord = clamp(coord, b.xy + texelSize * 0.5, b.zw - texelSize * 0.5);
  }
  gl_FragColor = texture2D(uSource, coord) / (1.0 + dissipation * dt);
}
)GLSL";

static const char* SHADER_DIVERGENCE = R"GLSL(
varying vec2 vUv, vL, vR, vT, vB;
uniform sampler2D uVelocity;
void main() {
  float L = texture2D(uVelocity, vL).x; float R = texture2D(uVelocity, vR).x;
  float T = texture2D(uVelocity, vT).y; float B = texture2D(uVelocity, vB).y;
  vec2 C = texture2D(uVelocity, vUv).xy;
  if (vL.x < 0.0) { L = -C.x; } if (vR.x > 1.0) { R = -C.x; }
  if (vT.y > 1.0) { T = -C.y; } if (vB.y < 0.0) { B = -C.y; }
  if (uClip == 1) {
    int m = monId(vUv);
    if (monId(vL) != m) L = -C.x; if (monId(vR) != m) R = -C.x;
    if (monId(vT) != m) T = -C.y; if (monId(vB) != m) B = -C.y;
  }
  gl_FragColor = vec4(0.5 * (R - L + T - B), 0.0, 0.0, 1.0);
}
)GLSL";

static const char* SHADER_CURL = R"GLSL(
varying vec2 vUv, vL, vR, vT, vB;
uniform sampler2D uVelocity;
void main() {
  float L = texture2D(uVelocity, vL).y; float R = texture2D(uVelocity, vR).y;
  float T = texture2D(uVelocity, vT).x; float B = texture2D(uVelocity, vB).x;
  gl_FragColor = vec4(0.5 * (R - L - T + B), 0.0, 0.0, 1.0);
}
)GLSL";

static const char* SHADER_VORTICITY = R"GLSL(
varying vec2 vUv, vL, vR, vT, vB;
uniform sampler2D uVelocity; uniform sampler2D uCurl; uniform float curl; uniform float dt;
void main() {
  float L = texture2D(uCurl, vL).x; float R = texture2D(uCurl, vR).x;
  float T = texture2D(uCurl, vT).x; float B = texture2D(uCurl, vB).x;
  float C = texture2D(uCurl, vUv).x;
  vec2 force = 0.5 * vec2(abs(T) - abs(B), abs(R) - abs(L));
  force /= length(force) + 0.0001;
  force *= curl * C; force.y *= -1.0;
  vec2 velocity = texture2D(uVelocity, vUv).xy + force * dt;
  gl_FragColor = vec4(clamp(velocity, vec2(-1000.0), vec2(1000.0)), 0.0, 1.0);
}
)GLSL";

static const char* SHADER_GRAVITY = R"GLSL(
varying vec2 vUv;
uniform sampler2D uVelocity; uniform sampler2D uDye; uniform float gravity; uniform float dt;
void main() {
  vec2 velocity = texture2D(uVelocity, vUv).xy;
  vec3 c = texture2D(uDye, vUv).xyz;
  float d = max(c.r, max(c.g, c.b));
  velocity.y -= gravity * min(d, 1.5) * dt;
  gl_FragColor = vec4(velocity, 0.0, 1.0);
}
)GLSL";

static const char* SHADER_PRESSURE = R"GLSL(
varying vec2 vUv, vL, vR, vT, vB;
uniform sampler2D uPressure; uniform sampler2D uDivergence;
void main() {
  float L = texture2D(uPressure, vL).x; float R = texture2D(uPressure, vR).x;
  float T = texture2D(uPressure, vT).x; float B = texture2D(uPressure, vB).x;
  if (uClip == 1) {
    int m = monId(vUv); float C = texture2D(uPressure, vUv).x;
    if (monId(vL) != m) L = C; if (monId(vR) != m) R = C;
    if (monId(vT) != m) T = C; if (monId(vB) != m) B = C;
  }
  gl_FragColor = vec4((L + R + B + T - texture2D(uDivergence, vUv).x) * 0.25, 0.0, 0.0, 1.0);
}
)GLSL";

static const char* SHADER_GRADSUB = R"GLSL(
varying vec2 vUv, vL, vR, vT, vB;
uniform sampler2D uPressure; uniform sampler2D uVelocity;
void main() {
  float L = texture2D(uPressure, vL).x; float R = texture2D(uPressure, vR).x;
  float T = texture2D(uPressure, vT).x; float B = texture2D(uPressure, vB).x;
  vec2 v = texture2D(uVelocity, vUv).xy;
  if (uClip == 1) {
    int m = monId(vUv); float C = texture2D(uPressure, vUv).x;
    bool wl = monId(vL) != m, wr = monId(vR) != m, wt = monId(vT) != m, wb = monId(vB) != m;
    if (wl) L = C; if (wr) R = C; if (wt) T = C; if (wb) B = C;
    v -= vec2(R - L, T - B);
    if ((wl && v.x < 0.0) || (wr && v.x > 0.0)) v.x = -v.x * 0.3;
    if ((wb && v.y < 0.0) || (wt && v.y > 0.0)) v.y = -v.y * 0.3;
    gl_FragColor = vec4(v, 0.0, 1.0);
    return;
  }
  gl_FragColor = vec4(v - vec2(R - L, T - B), 0.0, 1.0);
}
)GLSL";

static const char* SHADER_SCALE = R"GLSL(
varying vec2 vUv;
uniform sampler2D uTexture; uniform float value;
void main() { gl_FragColor = value * texture2D(uTexture, vUv); }
)GLSL";

static const char* SHADER_WAVE = R"GLSL(
varying vec2 vUv, vL, vR, vT, vB;
uniform sampler2D uWave; uniform float damping;
void main() {
  vec2 C = texture2D(uWave, vUv).xy;
  float L = texture2D(uWave, vL).x, R = texture2D(uWave, vR).x, T = texture2D(uWave, vT).x, B = texture2D(uWave, vB).x;
  if (uClip == 1) {
    int m = monId(vUv);
    if (m < 0) { gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0); return; }
    if (monId(vL) != m) L = C.x; if (monId(vR) != m) R = C.x;
    if (monId(vT) != m) T = C.x; if (monId(vB) != m) B = C.x;
  }
  float n = (L + R + T + B) * 0.5 - C.y;
  gl_FragColor = vec4(n * damping, C.x, 0.0, 1.0);
}
)GLSL";

static const char* SHADER_DROP = R"GLSL(
varying vec2 vUv;
uniform sampler2D uTarget; uniform float aspectRatio; uniform vec2 point; uniform float radius; uniform float strength;
void main() {
  vec2 p = vUv - point; p.x *= aspectRatio;
  vec4 w = texture2D(uTarget, vUv);
  if (uClip == 0 || monId(vUv) == monId(point)) w.x += strength * exp(-dot(p, p) / radius);
  gl_FragColor = w;
}
)GLSL";

static const char* SHADER_DISPLAY = R"GLSL(
varying vec2 vUv, vL, vR, vT, vB;
uniform sampler2D uTexture;
uniform int uMode; uniform float uBright; uniform vec3 uC1; uniform vec3 uC2; uniform int uRainbow;
uniform int uLayers; uniform vec3 uC3; uniform float uVal;
vec3 lay(float t) {
  if (uLayers == 2) return mix(uC1, uC2, smoothstep(0.15, 0.65, t));
  return mix(mix(uC1, uC2, smoothstep(0.08, 0.4, t)), uC3, smoothstep(0.45, 0.85, t));
}
vec3 tintOf(vec3 c) { float m = max(c.r, max(c.g, c.b)); return (m > 0.0001 ? c / m : vec3(1.0)) * uVal; }
float dens(vec3 c) { return max(c.r, max(c.g, c.b)); }
void main() {
  vec3 cC = texture2D(uTexture, vUv).xyz;
  if (uMode == 4) {
    float hL = texture2D(uTexture, vL).x, hR = texture2D(uTexture, vR).x;
    float hT = texture2D(uTexture, vT).x, hB = texture2D(uTexture, vB).x;
    vec2 g = vec2(hR - hL, hT - hB);
    vec3 n = normalize(vec3(-g * 6.0, 1.0));
    vec3 ld = normalize(vec3(-0.5, 0.6, 0.65));
    float spec = pow(max(dot(reflect(-ld, n), vec3(0.0, 0.0, 1.0)), 0.0), 60.0);
    float rim = clamp(length(g) * 3.0, 0.0, 1.0);
    vec3 light = (uC1 * rim * 0.55 + uC2 * spec * 0.9) * uBright;
    light = min(light, vec3(1.0));
    gl_FragColor = vec4(light, max(light.r, max(light.g, light.b)));
    return;
  }
  float dC = dens(cC);
  float dL = dens(texture2D(uTexture, vL).xyz), dR = dens(texture2D(uTexture, vR).xyz);
  float dT = dens(texture2D(uTexture, vT).xyz), dB = dens(texture2D(uTexture, vB).xyz);
  vec2 grad = vec2(dR - dL, dT - dB);
  float edge = length(grad);
  vec3 tint = tintOf(cC);
  vec3 light; float a;
  if (uMode == 0) {
    float e = smoothstep(0.0, 0.45, edge);
    float th = dC * 2.4;
    vec3 iri = 0.5 + 0.5 * cos(6.2832 * (vec3(1.0, 1.0, 1.0) * th + vec3(0.0, 0.33, 0.67)));
    iri = iri * iri;
    vec3 edgeCol = uLayers > 0 ? lay(clamp(dC * 1.6, 0.0, 1.0)) * (0.6 + 0.4 * dot(iri, vec3(0.333)))
                 : uRainbow == 1 ? iri : tint * (0.5 + 0.5 * dot(iri, vec3(0.333)));
    float spark = smoothstep(0.6, 1.0, e) * 0.12;
    light = (edgeCol * e * 0.62 + vec3(spark)) * uBright + vec3(clamp(dC, 0.0, 1.0) * 0.04);
    light = min(light, vec3(1.0));
    a = max(light.r, max(light.g, light.b));
  } else if (uMode == 1) {
    float t = 1.0 - exp(-dC * 2.2);
    vec3 n = normalize(vec3(-grad * 3.0, 1.0));
    float shade = 0.72 + 0.28 * dot(n, normalize(vec3(-0.4, 0.6, 0.7)));
    a = clamp(t * uBright, 0.0, 1.0);
    if (uLayers > 0) tint = lay(t);
    light = tint * shade * a;
  } else if (uMode == 2) {
    float t = 1.0 - exp(-dC * 1.6);
    vec3 col = mix(vec3(0.0), uC1, smoothstep(0.02, 0.35, t));
    col = mix(col, uC2, smoothstep(0.3, 0.7, t));
    col = mix(col, uLayers == 3 ? uC3 : vec3(1.0, 0.97, 0.9), smoothstep(0.72, 1.0, t));
    light = min(col * uBright * 1.2, vec3(1.0));
    a = max(light.r, max(light.g, light.b));
  } else if (uMode == 21) {
    float t = 1.0 - exp(-dC * 2.4);
    vec3 n = normalize(vec3(-grad * 8.0, 1.0));
    vec3 ld1 = normalize(vec3(-0.5, 0.7, 0.6));
    vec3 ld2 = normalize(vec3(0.6, -0.4, 0.7));
    float spec1 = pow(max(dot(reflect(-ld1, n), vec3(0.0, 0.0, 1.0)), 0.0), 42.0);
    float spec2 = pow(max(dot(reflect(-ld2, n), vec3(0.0, 0.0, 1.0)), 0.0), 18.0);
    float fres = pow(1.0 - max(n.z, 0.0), 2.2);
    vec3 base = uLayers > 0 ? lay(t) : mix(uC1 * 0.55, uC2, smoothstep(0.15, 0.85, t));
    vec3 col = base * (0.65 + 0.45 * n.y) + uC2 * spec2 * 0.55 + vec3(1.0, 0.99, 0.95) * (spec1 * 1.1 + fres * 0.35);
    a = clamp(smoothstep(0.03, 0.28, t) * uBright, 0.0, 1.0);
    light = min(col * uBright, vec3(1.0)) * a;
  } else if (uMode == 22) {
    float t = 1.0 - exp(-dC * 2.0);
    vec3 n = normalize(vec3(-grad * 4.5, 1.0));
    float frost = pow(clamp(edge * 2.4, 0.0, 1.0), 1.6);
    float glint = pow(max(dot(n, normalize(vec3(-0.3, 0.7, 0.65))), 0.0), 16.0);
    vec3 col = uLayers > 0 ? lay(t) : mix(uC1, uC2, clamp(frost * 0.8 + glint * 0.4, 0.0, 1.0));
    col += vec3(0.85, 0.96, 1.0) * (frost * 0.45 + glint * 0.25);
    a = clamp((t * 0.78 + frost * 0.35) * uBright, 0.0, 1.0);
    light = min(col * uBright, vec3(1.0)) * a;
  } else if (uMode == 23) {
    float t = 1.0 - exp(-dC * 2.2);
    vec3 n = normalize(vec3(-grad * 6.5, 1.0));
    float phase = dC * 3.8 + n.x * 1.8 - n.y * 1.4;
    vec3 holo = 0.5 + 0.5 * cos(6.2832 * (vec3(phase) + vec3(0.0, 0.33, 0.67)));
    float spec = pow(max(dot(reflect(-normalize(vec3(-0.4, 0.6, 0.7)), n), vec3(0.0, 0.0, 1.0)), 0.0), 28.0);
    vec3 col = mix(uC1 * 0.3, holo, 0.82) + vec3(spec * 0.75);
    a = clamp(smoothstep(0.02, 0.35, t) * uBright, 0.0, 1.0);
    light = min(col * uBright, vec3(1.0)) * a;
  } else if (uMode == 24) {
    float t = 1.0 - exp(-dC * 2.6);
    float rim = smoothstep(0.05, 0.45, edge * 1.8) + smoothstep(0.1, 0.45, t) * (1.0 - smoothstep(0.45, 0.82, t));
    vec3 rimCol = uLayers > 0 ? lay(clamp(rim, 0.0, 1.0)) : mix(uC1, uC2, smoothstep(0.2, 0.9, rim));
    vec3 coreCol = vec3(0.03, 0.01, 0.06);
    float coreMask = smoothstep(0.35, 0.85, t);
    vec3 col = mix(rimCol * rim * 1.3, coreCol, coreMask * 0.85) + rimCol * pow(clamp(edge * 2.2, 0.0, 1.0), 2.0) * 0.7;
    a = clamp(max(coreMask * 0.92, clamp(rim * 0.95, 0.0, 1.0)) * uBright, 0.0, 1.0);
    light = min(col * uBright, vec3(1.0));
  } else {
    float t = 1.0 - exp(-dC * 1.8);
    float rim = min(edge * 2.0, 1.0);
    if (uLayers > 0) tint = lay(t);
    light = min(tint * t * uBright + vec3(pow(rim, 2.0) * 0.25), vec3(1.0));
    a = max(light.r, max(light.g, light.b));
  }
  gl_FragColor = vec4(light, a);
}
)GLSL";

static const char* PARTICLE_VS = R"GLSL(#version 330 core
layout(location = 0) in vec2 aCorner;
layout(location = 1) in vec4 aPosSizeRot;
layout(location = 2) in vec4 aColor;
uniform vec2 uView; uniform int uKind; uniform float uWidth;
out vec2 vUv; out vec4 vColor;
void main() {
  float c = cos(aPosSizeRot.w), s = sin(aPosSizeRot.w);
  vec2 q = (uKind == 7 || uKind == 15) ? vec2(aCorner.x * aPosSizeRot.z, aCorner.y * uWidth)
         : uKind == 10 ? vec2(aCorner.x, aCorner.y * 0.5) * aPosSizeRot.z
         : uKind == 18 ? vec2(aCorner.x * 1.35, aCorner.y * 0.48) * aPosSizeRot.z
         : aCorner * aPosSizeRot.z;
  vec2 p = vec2(c * q.x - s * q.y, s * q.x + c * q.y);
  vec2 px = aPosSizeRot.xy + p;
  gl_Position = vec4(px.x / uView.x * 2.0 - 1.0, 1.0 - px.y / uView.y * 2.0, 0.0, 1.0);
  vUv = aCorner; vColor = aColor;
}
)GLSL";

static const char* PARTICLE_FS = R"GLSL(#version 330 core
in vec2 vUv; in vec4 vColor;
uniform int uKind; uniform vec3 uC2; uniform float uBright; uniform float uTime;
out vec4 fragColor;
vec4 glowOut(vec3 light) {
  light = min(light * uBright, vec3(1.0));
  return vec4(light, clamp(max(light.r, max(light.g, light.b)), 0.0, 1.0));
}
void main() {
  vec2 p = vUv;
  float r2 = dot(p, p);
  float A = vColor.a;
  if (uKind == 0) {
    float w = 0.28 + 0.32 * (p.y + 1.0) * 0.5;
    float m = 1.0 - smoothstep(0.86, 1.0, length(vec2(p.x / w * 0.62, p.y)));
    float v = step(0.62, p.y) * (1.0 - smoothstep(0.0, 0.06, abs(p.x) - (p.y - 0.62) * 0.55));
    m *= 1.0 - v;
    float t = clamp((p.y + 1.0) * 0.5, 0.0, 1.0);
    vec3 col = mix(uC2, vColor.rgb, smoothstep(0.0, 0.7, t));
    col += vec3(0.10) * (1.0 - smoothstep(0.0, 0.05, abs(p.x))) * (1.0 - t);
    float a = m * A;
    fragColor = vec4(min(col * uBright, vec3(1.0)) * a, a);
  } else if (uKind == 1 || uKind == 6) {
    float star = max(0.0, 1.0 - abs(p.x * p.y) * 28.0) * max(0.0, 1.0 - sqrt(r2));
    float core = exp(-r2 * 26.0);
    float glow = exp(-r2 * 5.0) * 0.25;
    float v = (star * (uKind == 6 ? 0.4 : 0.9) + core + glow) * A;
    fragColor = glowOut(vColor.rgb * v + vec3(core * 0.7 * A));
  } else if (uKind == 9) {
    vec2 h = vec2(p.x, -p.y) * 1.25 + vec2(0.0, 0.15);
    float f = pow(h.x * h.x + h.y * h.y - 1.0, 3.0) - h.x * h.x * h.y * h.y * h.y;
    float m = 1.0 - smoothstep(-0.02, 0.02, f);
    float hl = exp(-dot(p - vec2(-0.35, -0.35), p - vec2(-0.35, -0.35)) * 18.0) * 0.35;
    float a = m * A;
    fragColor = vec4(min((vColor.rgb + vec3(hl)) * uBright, vec3(1.0)) * a, a);
  } else if (uKind == 10 || uKind == 12) {
    float m = (1.0 - smoothstep(0.82, 0.9, abs(p.x))) * (1.0 - smoothstep(0.82, 0.9, abs(p.y)));
    float shade = uKind == 10 ? 0.75 + 0.25 * p.x : 1.0;
    float a = m * A;
    fragColor = vec4(min(vColor.rgb * shade * uBright, vec3(1.0)) * a, a);
  } else if (uKind == 13) {
    float r = sqrt(r2);
    float ang = atan(p.x, -p.y);
    float rad = 0.42 + 0.48 * pow(abs(cos(ang * 2.5)), 4.0);
    float m = 1.0 - smoothstep(rad - 0.05, rad, r);
    float glow = exp(-r2 * 4.0) * 0.3;
    fragColor = glowOut(vColor.rgb * (m * 0.9 + glow) * A + vec3(exp(-r2 * 30.0) * 0.4 * A));
  } else if (uKind == 14) {
    float m = (1.0 - smoothstep(0.96, 1.0, length(p - vec2(0.62, 0.0)))) * (1.0 - smoothstep(0.96, 1.0, length(p + vec2(0.62, 0.0))));
    float vein = (1.0 - smoothstep(0.0, 0.05, abs(p.x))) * 0.25;
    vec3 col = mix(uC2, vColor.rgb, 0.35 + 0.65 * clamp((p.y + 1.0) * 0.5, 0.0, 1.0)) * (1.0 - vein);
    float a = m * A;
    fragColor = vec4(min(col * uBright, vec3(1.0)) * a, a);
  } else if (uKind == 15) {
    float core = exp(-p.y * p.y * 6.0);
    float along = 1.0 - smoothstep(0.3, 1.0, abs(p.x));
    float a = core * along * A * 0.8;
    fragColor = vec4(min(vColor.rgb * uBright, vec3(1.0)) * a, a);
  } else if (uKind == 2 || uKind == 5 || uKind == 11) {
    float core = exp(-r2 * 30.0);
    float glow = exp(-r2 * 4.0) * (uKind == 2 ? 0.55 : 0.35);
    fragColor = glowOut((vColor.rgb * (core + glow) + vec3(core * 0.5)) * A);
  } else if (uKind == 3) {
    float ang = atan(p.y, p.x);
    float arms = pow(abs(cos(ang * 3.0)), 40.0) * max(0.0, 1.0 - sqrt(r2));
    float disc = 1.0 - smoothstep(0.15, 0.45, sqrt(r2));
    float a = clamp(disc * 0.9 + arms * 0.6, 0.0, 1.0) * A;
    vec3 col = min(vColor.rgb * uBright, vec3(1.0));
    fragColor = vec4(col * a, a);
  } else if (uKind == 4) {
    float r = sqrt(r2);
    float rim = exp(-pow((r - 0.86) / 0.07, 2.0));
    float inner = (1.0 - smoothstep(0.7, 0.9, r)) * 0.06;
    float ang = atan(p.y, p.x);
    vec3 film = 0.5 + 0.5 * cos(ang * 2.0 + uTime * 1.5 + vec3(0.0, 2.1, 4.2));
    vec3 col = mix(vColor.rgb, film, 0.6);
    float hl = exp(-dot(p - vec2(-0.38, -0.42), p - vec2(-0.38, -0.42)) * 40.0);
    vec3 light = (col * (rim * 0.85 + inner) + vec3(hl * 0.9)) * A;
    float a = clamp(max(light.r, max(light.g, light.b)) + inner * A, 0.0, 1.0);
    fragColor = vec4(min(light * uBright, vec3(1.0)), a);
  } else if (uKind == 7) {
    float core = exp(-p.y * p.y * 30.0);
    float glow = exp(-p.y * p.y * 3.0) * 0.5;
    float ends = 1.0 - smoothstep(0.9, 1.0, abs(p.x));
    fragColor = glowOut((vec3(core * 0.9) + vColor.rgb * (core + glow)) * A * ends);
  } else if (uKind == 16) {
    float flap = 0.35 + 0.65 * abs(sin(uTime * 16.0 + vColor.a * 12.0));
    vec2 bp = vec2(abs(p.x) / max(flap, 0.22), p.y);
    float upper = 1.0 - smoothstep(0.45, 0.62, length((bp - vec2(0.48, -0.22)) * vec2(1.0, 1.35)));
    float lower = 1.0 - smoothstep(0.32, 0.48, length((bp - vec2(0.36, 0.34)) * vec2(1.15, 1.25)));
    float body = 1.0 - smoothstep(0.06, 0.12, length(vec2(p.x * 2.2, p.y * 0.85)));
    float wings = clamp(max(upper, lower), 0.0, 1.0);
    vec3 col = mix(uC2, vColor.rgb, clamp(bp.x, 0.0, 1.0)) * wings + vec3(1.0) * body * 0.9;
    float glow = exp(-r2 * 4.5) * 0.28;
    fragColor = glowOut((col * 0.95 + vColor.rgb * glow) * A);
  } else if (uKind == 17) {                           // prism crystal shard (faceted glowing diamond)
    float d = abs(p.x) * 1.35 + abs(p.y) * 0.85;
    float body = 1.0 - smoothstep(0.76, 0.88, d);
    float edge = exp(-pow((d - 0.78) / 0.08, 2.0));
    float facet = 0.65 + 0.35 * step(0.0, p.x * p.y) + 0.25 * (1.0 - smoothstep(0.0, 0.14, abs(p.x - p.y * 0.4)));
    vec3 prism = mix(vColor.rgb, uC2, clamp(p.y * 0.5 + 0.5, 0.0, 1.0));
    vec3 col = prism * body * facet + vec3(1.0) * edge * 0.85;
    fragColor = glowOut(col * A);
  } else if (uKind == 18) {
    float curve = p.y - 0.14 * sin(p.x * 2.4);
    float env = max(0.0, 1.0 - p.x * p.x);
    float plume = 1.0 - smoothstep(env * 0.48, env * 0.72, abs(curve));
    float quill = (1.0 - smoothstep(0.02, 0.06, abs(curve))) * (1.0 - step(0.92, abs(p.x)));
    float barbs = 0.85 + 0.15 * sin((p.x * 22.0 + abs(curve) * 14.0));
    vec3 col = mix(vColor.rgb, uC2, clamp((p.x + 1.0) * 0.5, 0.0, 1.0)) * barbs + vec3(0.25) * quill;
    float a = clamp(max(plume * 0.88, quill), 0.0, 1.0) * A;
    fragColor = vec4(min(col * uBright, vec3(1.0)) * a, a);
  } else if (uKind == 19) {                           // arcane magic ring (Doctor Strange style geometric seal)
    float r = sqrt(r2);
    float outer = exp(-pow((r - 0.84) / 0.045, 2.0));
    float inner = exp(-pow((r - 0.54) / 0.04, 2.0));
    float ang = atan(p.y, p.x);
    float ticks = smoothstep(0.4, 0.8, cos(ang * 12.0)) * exp(-pow((r - 0.70) / 0.09, 2.0));
    float hex = exp(-pow((r - 0.48 / max(0.5, cos(mod(ang + 0.5236, 1.0472) - 0.5236))) / 0.045, 2.0));
    float seal = clamp(outer + inner * 0.8 + ticks * 0.65 + hex * 0.75, 0.0, 1.5);
    vec3 col = mix(vColor.rgb, uC2, clamp(outer * 0.6, 0.0, 1.0)) * seal + vec3(1.0) * outer * 0.25;
    fragColor = glowOut(col * A);
  } else if (uKind == 20) {
    float star = max(0.0, 1.0 - abs(p.x * p.y) * 20.0) * max(0.0, 1.0 - sqrt(r2));
    float core = exp(-r2 * 22.0);
    float halo = exp(-r2 * 4.5) * 0.45;
    fragColor = glowOut((vColor.rgb * (star * 0.85 + halo) + mix(vColor.rgb, vec3(1.0), 0.7) * core) * A);
  } else {
    float r = sqrt(r2);
    float ring = exp(-pow((r - 0.85) / 0.05, 2.0)) + exp(-pow((r - 0.85) / 0.18, 2.0)) * 0.3;
    fragColor = glowOut(vColor.rgb * ring * A);
  }
}
)GLSL";
