#pragma once
// One light for the whole world: a sun just gone behind the hills, the sky it left, and the car's own lamps.
inline const char* kCommon = R"(#version 330 core
uniform vec3 uEye, uSun; uniform float uTime; uniform sampler2D uNoise;
uniform mat4 uCar, uCarInv; uniform vec3 uLampL, uLampR, uLampDir; uniform float uBrake;
vec3 sky(vec3 d) {
    float h = max(d.y, 0.0), s = max(dot(d, uSun), 0.0);
    vec3 c = mix(vec3(0.60, 0.30, 0.20), vec3(0.17, 0.15, 0.27), smoothstep(0.0, 0.22, h)); c = mix(c, vec3(0.035, 0.05, 0.13), smoothstep(0.12, 0.75, h));
    c += vec3(0.95, 0.36, 0.10) * pow(s, 7.0) * exp(-h * 6.0) * 0.8 + vec3(1.0, 0.6, 0.3) * pow(s, 60.0) * exp(-h * 9.0) * 0.6; return c; }
vec3 air(vec3 c, vec3 p) { vec3 d = p - uEye; float l = length(d); vec3 v = d / l; float f = 1.0 - exp(-l * 0.0011 - l * l * 0.0000009); return mix(c, sky(normalize(vec3(v.x, max(v.y, 0.02) , v.z))) * 0.82, f); }
float lampCone(vec3 p, vec3 o, vec3 n) { vec3 d = p - o; float l = length(d); d /= l; float a = dot(d, uLampDir); float side = smoothstep(0.80, 0.985, a) + 1.5 * smoothstep(0.965, 0.998, a); float cut = 1.0 - smoothstep(-0.012, 0.035, d.y - uLampDir.y); return side * (0.15 + 0.85 * cut) * (0.25 + 0.75 * max(dot(n, -d), 0.0)) * 26.0 / (12.0 + l * l * 0.045) * smoothstep(0.2, 1.2, l) * smoothstep(220.0, 170.0, l); }
// The car's own shadow, worked out from its shape instead of drawn into a map.
float shade(vec3 p) { if (dot(p - uCar[3].xyz, p - uCar[3].xyz) > 60.0) return 1.0; vec3 q = (uCarInv * vec4(p, 1.0)).xyz; if (dot(q, q) > 60.0) return 1.0; float drop = max(-q.y - 0.05, 0.0);
    vec2 e = abs(q.xz - vec2(0.0, 0.05)) - vec2(0.78, 2.0); float d = length(max(e, 0.0)) + min(max(e.x, e.y), 0.0); return mix(0.13, 1.0, smoothstep(-0.38, 0.42 + drop * 0.6, d)); }
vec3 light(vec3 alb, vec3 n, vec3 p, float gloss, float open) {
    vec3 amb = mix(vec3(0.12, 0.085, 0.075), vec3(0.32, 0.29, 0.42), n.y * 0.5 + 0.5); amb += vec3(0.62, 0.29, 0.13) * pow(max(dot(n, normalize(vec3(uSun.x, 0.25, uSun.z))), 0.0), 1.5) * 0.75;
    vec3 c = alb * amb * open; vec3 far = p - uLampL; if (dot(far, uLampDir) > 0.0 && dot(far, far) < 48400.0) c += alb * vec3(1.0, 0.90, 0.72) * (lampCone(p, uLampL, n) + lampCone(p, uLampR, n)) * 0.62;
    if (dot(far, far) < 900.0) { vec3 back = (uCar * vec4(0.0, 0.25, 2.25, 1.0)).xyz; vec3 bd = back - p; c += alb * vec3(1.0, 0.06, 0.03) * (0.05 + uBrake * 0.5) * max(dot(n, normalize(bd)), 0.0) / (0.4 + dot(bd, bd)) * step(0.0, dot(-bd, (uCar * vec4(0.0, 0.0, 1.0, 0.0)).xyz)); }
    if (gloss <= 0.0) return c; vec3 v = normalize(uEye - p); float f = pow(1.0 - max(dot(n, v), 0.0), 5.0); c += sky(reflect(-v, n)) * gloss * (0.04 + 0.96 * f) * open; return c; }
vec3 film(vec3 c) { c *= 1.5; c = (c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14); return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2)); }
)";
inline const char* kSkyV = "#version 330 core\nout vec2 q; void main(){ q = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0; gl_Position = vec4(q, 0.99999, 1.0); }";
inline const char* kSkyF = R"(in vec2 q; out vec4 o; uniform vec3 uF, uR, uU; uniform vec2 uTan;
void main() { vec3 d = normalize(uF + uR * q.x * uTan.x + uU * q.y * uTan.y); vec3 c = sky(d);
    if (d.y > 0.01) { vec2 u = d.xz / (d.y + 0.12); float n = texture(uNoise, u * 0.055 + uTime * 0.0004).r * 0.6 + texture(uNoise, u * vec2(0.21, 0.13)).r * 0.4; float cl = smoothstep(0.50, 0.78, n) * smoothstep(0.0, 0.12, d.y);
        c = mix(c, mix(vec3(0.13, 0.10, 0.17), vec3(0.95, 0.40, 0.22), pow(max(dot(d, uSun), 0.0), 3.0) * 0.8 + 0.12), cl * 0.6);
        vec3 g = floor(d * 190.0); float h = fract(sin(dot(g, vec3(12.9, 78.2, 37.7))) * 43758.5); c += vec3(0.8, 0.85, 1.0) * step(0.9975, h) * smoothstep(0.25, 0.7, d.y) * (1.0 - cl) * 0.5; }
    o = vec4(film(c), 1.0); })";
inline const char* kWorldV = "#version 330 core\nlayout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; layout(location=3) in vec2 aU;\nuniform mat4 uVP; out vec3 p, n; out vec4 c; out vec2 u; void main(){ p = aP; n = aN; c = aC; u = aU; gl_Position = uVP * vec4(aP, 1.0); }";
// aC.a says what it is: 0 land, 0.4 plain, 1 road
inline const char* kWorldF = R"(in vec3 p, n; in vec4 c; in vec2 u; out vec4 o;
void main() { vec3 N = normalize(n), a = c.rgb; float gloss = 0.0; float far = length(p - uEye);
    if (c.a > 0.8) { float x = abs(u.x), g = texture(uNoise, p.xz * 0.37).r, big = texture(uNoise, p.xz * 0.013).r, fine = texture(uNoise, p.xz * 2.3).g;
        a = vec3(0.075, 0.073, 0.078) * (0.72 + 0.5 * g) * (0.75 + 0.5 * big) + (fine - 0.5) * 0.028; a *= 1.0 - 0.22 * exp(-pow((x - 1.55) * 2.2, 2.0)); // two worn tracks
        float w = fwidth(u.x) + 0.012, wear = smoothstep(0.28, 0.5, g * 0.6 + fine * 0.5); float edge = smoothstep(0.075 + w, 0.075 - w * 0.5, abs(x - 4.15)); float dash = smoothstep(0.07 + w, 0.07 - w * 0.5, x) * step(fract(u.y / 9.0), 0.42);
        a = mix(a, vec3(0.62, 0.60, 0.55), edge * wear * 0.85); a = mix(a, vec3(0.70, 0.52, 0.20), dash * wear * 0.9);
        float damp = smoothstep(0.52, 0.66, big * 0.7 + g * 0.3); gloss = mix(0.22, 0.75, damp); a *= mix(1.0, 0.72, damp);
        float verge = smoothstep(4.45, 4.75, x + (g - 0.5) * 0.35); a = mix(a, vec3(0.20, 0.105, 0.055) * (0.6 + 0.8 * g), verge); gloss *= 1.0 - verge;
        float grass = smoothstep(5.8, 8.5, x + (g - 0.5) * 3.0); a = mix(a, c.rgb * (0.55 + 0.9 * g), grass); }
    else if (c.a < 0.2) { float g = texture(uNoise, p.xz * 0.11).r, f = texture(uNoise, p.xz * 0.9).g; float rows = c.a * 10.0; a *= (0.6 + 0.8 * g) * (0.75 + 0.5 * f);
        if (rows > 0.05) { float r = abs(fract(p.y * 0.62 + g * 0.25) - 0.5) * 2.0; a = mix(a, mix(vec3(0.05, 0.035, 0.02), a * 1.25, smoothstep(0.12, 0.4, r)), rows * exp(-far * 0.006)); } }
    float s = shade(p); vec3 l = light(a, N, p, gloss, s); o = vec4(film(air(l, p)), 1.0); })";
inline const char* kCarV = "#version 330 core\nlayout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC;\nuniform mat4 uVP, uM; out vec3 p, n, q; out vec4 c; void main(){ q = aP; p = (uM * vec4(aP, 1.0)).xyz; n = mat3(uM) * aN; c = aC; gl_Position = uVP * vec4(p, 1.0); }";
// aC.a: 0 paint, 0.25 glass, 0.5 wheel, 0.75 matt
inline const char* kCarF = R"(in vec3 p, n, q; in vec4 c; out vec4 o; uniform vec4 uAxle; uniform float uLit;
void main() { vec3 N = normalize(n), v = normalize(uEye - p); vec3 a = c.rgb; vec3 glow = vec3(0.0); float gloss = 0.0;
    if (c.a > 0.4 && c.a < 0.6) { // wheel: q.yz is the face
        float r = length(q.yz); if (r < 0.235) { float t = atan(q.z, q.y), s = abs(sin(t * 2.5)); float spoke = smoothstep(0.34, 0.50, s + (r < 0.075 ? 1.0 : 0.0)) ; a = mix(vec3(0.012), vec3(0.30, 0.27, 0.23), spoke); gloss = spoke * 0.6; if (r > 0.212) { a = vec3(0.34, 0.31, 0.27); gloss = 0.7; } } else a = vec3(0.020); }
    else { float dz = min(abs(q.z - uAxle.x), abs(q.z - uAxle.y)); if (c.a < 0.1 && abs(q.x) > 0.58 && length(vec2(dz, q.y - uAxle.z)) < 0.395) discard;
        if (!gl_FrontFacing) { o = vec4(film(air(vec3(0.004), p)), 1.0); return; }
        float y = q.y + 0.48; if (c.a < 0.1) { gloss = 0.85; float cut = 1.0;
            cut *= smoothstep(0.004, 0.010, abs(q.z + 0.62 + (y - 0.5) * 0.12)); cut *= smoothstep(0.004, 0.010, abs(q.z - 0.66)); if (abs(N.y) < 0.98 && y > 0.86) cut = 1.0; if (y < 0.24) { a = vec3(0.012); gloss = 0.1; } a *= mix(0.25, 1.0, cut);
            if (q.z < -1.80 && y > 0.545 && y < 0.625 && abs(q.x) > 0.36 && abs(q.x) < 0.76) { glow = vec3(1.0, 0.93, 0.80) * 2.4; a = vec3(0.02); }
            if (q.z < -1.95 && y > 0.27 && y < 0.43 && abs(q.x) < 0.52) { a = vec3(0.008) * step(0.5, fract(y * 26.0)); gloss = 0.1; }
            if (q.z > 2.02 && y > 0.655 && y < 0.785 && abs(q.x) < 0.78) { a = vec3(0.010); gloss = 0.5; if (y > 0.69 && y < 0.75) glow = vec3(1.0, 0.012, 0.006) * (0.42 + 1.9 * uBrake) * (abs(q.x) > 0.34 ? 1.0 : 0.22); } if (q.z > 2.0 && y < 0.50) { a = vec3(0.012); gloss = 0.1; }
        } else if (c.a < 0.3) gloss = 1.0; }
    float under = smoothstep(-0.55, 0.05, q.y) ; vec3 l = light(a, N, p, 0.0, mix(0.35, 1.0, under)); float f = pow(1.0 - max(dot(N, v), 0.0), 5.0); vec3 r = reflect(-v, N); vec3 env = r.y > -0.05 ? sky(r) : vec3(0.03, 0.028, 0.03);
    env = mix(vec3(0.03, 0.028, 0.03), sky(normalize(vec3(r.x, max(r.y, 0.0), r.z))), smoothstep(-0.12, 0.10, r.y)); l += env * gloss * (0.07 + 0.93 * f) * 1.1; vec3 h = normalize(v + normalize(vec3(uSun.x, 0.12, uSun.z))); l += vec3(1.0, 0.5, 0.25) * pow(max(dot(N, h), 0.0), 90.0) * gloss * 0.9;
    o = vec4(film(air(l + glow, p)), 1.0); })";
// Marks and smoke. Smoke covers a lot of screen, so its light is worked out at the corners only.
inline const char* kFxV = R"(layout(location=0) in vec3 aP; layout(location=1) in vec4 aC; layout(location=2) in vec2 aU;
uniform mat4 uVP; uniform float uSoft; out vec3 p, l; out vec4 c; out vec2 u;
void main() { p = aP; c = aC; u = aU; vec3 q = vec3(0.010); if (uSoft > 0.5) { q = light(vec3(0.62), vec3(0.0, 1.0, 0.0), p, 0.0, 1.0); vec3 back = (uCar * vec4(0.0, 0.2, 2.3, 1.0)).xyz - p; q = (q + vec3(1.0, 0.08, 0.04) * (0.04 + 0.35 * uBrake) / (0.6 + dot(back, back))) * c.b; }
    l = film(air(q, p)); gl_Position = uVP * vec4(aP, 1.0); })";
inline const char* kFxF = R"(#version 330 core
in vec3 p, l; in vec4 c; in vec2 u; out vec4 o; uniform float uSoft; uniform sampler2D uNoise;
void main() { if (uSoft < 0.5) { o = vec4(l, c.a * smoothstep(1.0, 0.55, abs(u.x)) * (0.55 + 0.6 * texture(uNoise, p.xz * 1.7).g)); return; }
    float r = length(u); if (r > 1.35) discard; o = vec4(l, smoothstep(1.0, 0.15, r + (texture(uNoise, u * 0.11 + c.rg).r - 0.5) * 0.7) * c.a); })";
inline const char* kHudV = "#version 330 core\nlayout(location=0) in vec2 aP; layout(location=1) in vec2 aU; layout(location=2) in vec4 aC; uniform vec2 uSize; out vec2 u; out vec4 c; void main(){ u = aU; c = aC; gl_Position = vec4(aP / uSize * vec2(2.0, -2.0) + vec2(-1.0, 1.0), 0.0, 1.0); }";
inline const char* kHudF = "#version 330 core\nin vec2 u; in vec4 c; out vec4 o; uniform sampler2D uFont; void main(){ o = vec4(c.rgb, c.a * (u.x < 0.0 ? 1.0 : texture(uFont, u).r)); }";
