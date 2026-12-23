#pragma once
// One light for the whole world: a sun just gone behind the hills, the sky it left, and the car's own lamps.
inline const char* kCommon = R"(#version 330 core
#define LAMPS 0.00416667
uniform vec3 uEye, uSun; uniform float uTime; uniform sampler2D uNoise;
uniform mat4 uCar; uniform vec3 uLampL, uLampR, uLampDir; uniform float uBrake; uniform vec3 uFlash; uniform vec4 uPool[3]; uniform vec3 uPoolC[3]; uniform float uWet; uniform sampler2D uLamps; uniform vec3 uLampsAt; uniform float uNight, uCity, uDay, uRain, uCloud, uPen;
vec3 sky(vec3 d) {
    float h = max(d.y, 0.0), s = max(dot(d, uSun), 0.0);
    vec3 c = mix(vec3(0.52, 0.235, 0.165), vec3(0.135, 0.115, 0.235), smoothstep(0.0, 0.20, h)); c = mix(c, vec3(0.035, 0.05, 0.13), smoothstep(0.12, 0.75, h));
    c += vec3(0.95, 0.36, 0.10) * pow(s, 7.0) * exp(-h * 6.0) * 0.8 + vec3(1.0, 0.6, 0.3) * pow(s, 60.0) * exp(-h * 9.0) * 0.6;
    vec3 n = mix(vec3(0.050, 0.046, 0.105), vec3(0.009, 0.013, 0.040), smoothstep(0.0, 0.45, h)) + mix(vec3(0.030, 0.014, 0.030), vec3(0.30, 0.125, 0.10), uCity) * exp(-h * 7.0); // night, with a town's glow under it
    if (uDay > 0.0) { vec3 b = mix(vec3(0.50, 0.40, 0.29), vec3(0.19, 0.33, 0.45), smoothstep(0.0, 0.20, h)); b = mix(b, vec3(0.045, 0.145, 0.32), smoothstep(0.12, 0.85, h)); // full light: dust low down, deep blue above
        c = mix(c, b + vec3(1.0, 0.74, 0.44) * (pow(s, 9.0) * 0.22 + pow(s, 700.0) * 2.0), uDay); }
    c = mix(c, n, uNight);
    if (uRain > 0.0) c = mix(c, mix(mix(vec3(0.165, 0.125, 0.170), vec3(0.028, 0.031, 0.054) + vec3(0.085, 0.045, 0.045) * uCity * exp(-h * 4.0), uNight), vec3(0.30, 0.33, 0.365), uDay) * (1.0 - 0.4 * h), uRain * 0.88);
    return c; }
uniform vec3 uHzn, uZen, uGlow, uLo, uHi, uKey, uKeyDir; // the same sky and its light, summed up once a picture: see Scene::sums
vec3 mirror(vec3 d) { float h = max(d.y, 0.0), s = max(dot(d, uSun), 0.0); s *= s; s *= s; return mix(uZen, uHzn, exp2(-h * 7.0)) + uGlow * (s * s * exp2(-h * 8.0)); }
vec4 haze(vec3 p) { vec3 d = p - uEye; float l = length(d); return vec4(mirror(d / l) * 0.82, 1.0 - exp((-l * 0.00055 - l * l * 0.00000022) * (1.0 + 3.2 * uRain))); }
vec3 air(vec3 c, vec3 p) { vec4 h = haze(p); return mix(c, h.rgb, h.a); }
float lampCone(vec3 p, vec3 o, vec3 n) { vec3 d = p - o; float l = length(d); d /= l; float a = dot(d, uLampDir); float side = smoothstep(0.80, 0.985, a) + 1.5 * smoothstep(0.965, 0.998, a); float cut = 1.0 - smoothstep(-0.012, 0.035, d.y - uLampDir.y); return side * (0.15 + 0.85 * cut) * (0.25 + 0.75 * max(dot(n, -d), 0.0)) * 26.0 / (12.0 + l * l * 0.045) * smoothstep(0.2, 1.2, l) * smoothstep(220.0, 170.0, l); }
// Ink: light falls in a few flat tones, and where one tone meets the next a pen has worked: strokes, not a gradient.
// `gPen` is where on the thing itself this is, so the strokes stay on it when it moves.
vec3 gPen = vec3(0.0);
float strokes(vec3 n) { vec3 b = abs(n); if (uPen < 0.8 && b.y > 0.8) return texture(uNoise, gPen.xz * 0.17).r * 1.5 - 0.25; // the ground is brushed, not hatched
    return texture(uNoise, (b.y > b.x && b.y > b.z ? gPen.xz : b.x > b.z ? gPen.zy : gPen.xy) * uPen).b; }
vec3 toned(vec3 l, float pen) { float m = max(l.r, max(l.g, l.b)) + 1e-4, x = (log2(m) + 5.5) * 0.62, t = floor(x + mix(0.5, pen, uPen < 0.8 ? 0.60 : 0.92)); return l * exp2(t / 0.62 - 5.5) / m; }
vec3 light(vec3 alb, vec3 n, vec3 p, float gloss, float open) {
    float key = max(dot(n, uKeyDir), 0.0); vec3 l = (mix(uLo, uHi, n.y * 0.5 + 0.5) + uKey * key * key) * open;
    vec3 far = p - (uLampL + uLampR) * 0.5; float d2 = dot(far, far), along = dot(far, uLampDir);
    if (along > 0.0 && d2 < 48400.0 && along * along > d2 * 0.55) l += vec3(1.24, 1.12, 0.89) * lampCone(p, p - far, n);
    float over = max(p.y - uLampsAt.y - 6.5, 0.0); l += texture(uLamps, (p.xz - uLampsAt.xz) * LAMPS + 0.5).rgb / (1.0 + over * over * 0.03); // every lamp about, from above: see Scene::lampMap
    l = toned(l, strokes(n));
    vec3 c = alb * l; if (gloss <= 0.0) return c; vec3 v = normalize(uEye - p); float f = 1.0 - max(dot(n, v), 0.0); f *= f; return c + mirror(reflect(-v, n)) * gloss * (0.04 + 0.96 * f * f) * open; }
// Street lamps sliding along anything shiny
vec3 lampShine(vec3 p, vec3 r) { vec3 sc = vec3(0.0); for (int i = 0; i < 3; ++i) { vec3 q = uPool[i].xyz - p; float d = length(q); sc += uPoolC[i] * smoothstep(0.970, 0.984, dot(r, q) / d) * 4.0 / (1.0 + d * 0.22); } return sc; }
vec3 film(vec3 c) { c *= 1.5; c = (c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14); return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2)); }
)";
inline const char* kSkyV = "#version 330 core\nout vec2 q; void main(){ q = vec2((gl_VertexID << 1) & 2, gl_VertexID & "
                           "2) * 2.0 - 1.0; gl_Position = vec4(q, 0.99999, 1.0); }";
inline const char* kSkyF = R"(in vec2 q; out vec4 o; uniform vec3 uF, uR, uU; uniform vec2 uTan;
void main() { vec3 d = normalize(uF + uR * q.x * uTan.x + uU * q.y * uTan.y); vec3 c = sky(d);
    if (d.y > 0.01) { vec2 u = d.xz / (d.y + 0.12); float n = texture(uNoise, u * 0.055 + uTime * 0.0004).r * 0.6 + texture(uNoise, u * vec2(0.21, 0.13)).r * 0.4; float cl = smoothstep(0.62 - 0.45 * uCloud, 0.90 - 0.35 * uCloud, n) * smoothstep(0.0, 0.12, d.y);
        c = mix(c, mix(vec3(0.13, 0.10, 0.17), vec3(0.95, 0.40, 0.22), pow(max(dot(d, uSun), 0.0), 3.0) * 0.8 + 0.12) * mix(1.0, 0.16, uNight) * (1.0 - 0.6 * uRain), cl * 0.6 * (1.0 - uDay));
        if (uDay > 0.0) c = mix(c, mix(vec3(0.40, 0.44, 0.52), vec3(0.95, 0.88, 0.78), smoothstep(0.45, 0.8, n + 0.25 * dot(d, uSun)) * (1.0 - uRain)) * (1.0 - 0.45 * uRain), cl * 0.85 * uDay);
        vec3 g = floor(d * 190.0); float h = fract(sin(dot(g, vec3(12.9, 78.2, 37.7))) * 43758.5); c += vec3(0.8, 0.85, 1.0) * step(0.9975, h) * smoothstep(0.25, 0.7, d.y) * (1.0 - cl) * mix(0.5, 1.1, uNight) * (1.0 - uDay) * (1.0 - uRain);
        vec3 md = d - normalize(vec3(0.42, 0.40, -0.81)); float mr = length(md); c += uNight * (1.0 - 0.95 * uRain) * (vec3(0.95, 0.90, 0.80) * smoothstep(0.034, 0.031, mr) * (0.75 + 0.35 * texture(uNoise, md.xy * 9.0).r) + vec3(0.10, 0.10, 0.16) * exp(-mr * 9.0)) * (1.0 - cl * 0.7); }
    float az = atan(d.x, -d.z), up = d.y; c += uFlash * (0.5 + texture(uNoise, vec2(az * 0.4, up)).r) * exp(-abs(up - 0.12) * 7.0);
    float mt = 0.155 - 0.30 * pow(abs(az + 0.95), 1.15) + 0.006 * texture(uNoise, vec2(az * 1.9, 0.3)).r; mt = min(mt, 0.118 + 0.007 * texture(uNoise, vec2(az * 3.1, 0.7)).r); // the old volcano, flat on top, a little snow left
    if (up < mt) { float snow = smoothstep(0.004, -0.004, mt - 0.030 - up + 0.030 * (texture(uNoise, vec2(az * 4.7, 0.2)).r - 0.5) - 0.012); float dim = mix(1.0, 0.30, uNight); vec3 rock = mix(c, vec3(0.115, 0.085, 0.155) * dim, 0.62 * smoothstep(-0.02, 0.10, up) + 0.25); c = mix(rock, vec3(0.62, 0.42, 0.42) * dim, snow * 0.75); c = mix(c, sky(vec3(d.x, 0.03, d.z)), max(uRain * 0.92, 0.25 * uDay)); }
    for (int i = 0; i < 3; ++i) { float k = float(i), h2 = 0.052 - 0.017 * k + (0.050 - 0.010 * k) * (texture(uNoise, vec2(az * (0.30 + 0.17 * k) + 0.31 * k, 0.13 + 0.21 * k)).r - 0.42); if (up < h2) c = mix(c, mix(vec3(0.36, 0.17, 0.155), vec3(0.085, 0.058, 0.105), 0.25 + 0.30 * k) * mix(1.0, 0.26, uNight), 0.75 * (1.0 - 0.8 * max(uRain, 0.55 * uDay))); }
    if (uDay > 0.0 && up < 0.05) c = mix(c, vec3(0.24, 0.30, 0.31), 0.35 * uDay * (1.0 - uRain) * smoothstep(0.05, 0.02, up));
    o = vec4(film(c), 1.0); })";
// Where a corner of the land is right now. Two programs draw the same land and must agree to the last bit.
inline const char* kWind = R"(uniform vec3 uGust; invariant gl_Position;
vec3 blown(vec3 at, float k, float loose) { vec3 p = at;
    if (k > 0.35 && k < 0.45 && loose > 0.0) { // leaves, grass and flags move in the wind, and in the draught of the car
        float t = uTime * 1.7 + at.x * 0.11 + at.z * 0.07; p.xz += vec2(0.8, 0.5) * loose * (sin(t) + 0.45 * sin(t * 2.9 + at.x));
        vec3 q = at - uGust; float w = exp(-dot(q, q) * 0.045); p.xz += normalize(q.xz + 0.001) * w * loose * 2.2; }
    return p; }
)";
inline const char* kWorldV =
    R"(layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; layout(location=3) in vec2 aU;
uniform mat4 uVP; out vec3 p, n; out vec4 c, fog; out vec2 u;
void main() { p = blown(aP, aC.a, aU.x); n = aN; c = vec4(aC.rgb * aC.rgb * 4.0, aC.a); u = aU; fog = haze(p); gl_Position = uVP * vec4(p, 1.0); })";
// Only how far away the land is, no colour
inline const char* kDepthV = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=2) in vec4 aC; layout(location=3) in vec2 aU; uniform mat4 uVP; uniform float uTime;
)";
inline const char* kDepthMain = "void main() { gl_Position = uVP * vec4(blown(aP, aC.a, aU.x), 1.0); }";
// The numbers in c.a are named in shapes.hpp. On tarmac the colour carries the road's half width, how strongly its
// lines are painted, and its type: 0 earth, 1 one lane each way, 2 an avenue.
inline const char* kWorldF =
    R"(in vec3 p, n; in vec4 c, fog; in vec2 u; out vec4 o; uniform sampler2D uArt; uniform sampler2DArray uWalls;
float hash(vec2 q) { return fract(sin(dot(q, vec2(12.9898, 78.233))) * 43758.5453); }
void main() {
    gPen = p; float k = c.a, gloss = 0.0, far = length(p - uEye); vec3 N = normalize(n), a = c.rgb, glow = vec3(0.0);
    if (k > 0.85 && k < 0.95) { o = vec4(film(mix(a * (1.0 - 0.45 * uDay), fog.rgb, fog.a)), 1.0); return; } // lit from inside
    if (k < 0.2) { // land
        float g = texture(uNoise, p.xz * 0.11).r, f = texture(uNoise, p.xz * 0.9).g, rows = k * 10.0; a *= (0.6 + 0.8 * g) * (0.75 + 0.5 * f);
        if (rows > 0.05) { float r = abs(fract(p.y * 0.62 + g * 0.25) - 0.5) * 2.0; a = mix(a, mix(vec3(0.05, 0.035, 0.02), a * 1.25, smoothstep(0.12, 0.4, r)), rows * exp(-far * 0.006)); }
    } else if (k > 0.95) { // the road
        float x = abs(u.x), H = c.r * 16.0, g = texture(uNoise, p.xz * 0.37).r, big = texture(uNoise, p.xz * 0.013).r, fine = texture(uNoise, p.xz * 2.3).g;
        float lane = c.b > 1.5 ? abs(x - H * 0.5) : x, mid = c.b > 1.5 ? H * 0.25 : H * 0.5;
        vec3 earth = vec3(0.20, 0.105, 0.055) * (0.6 + 0.8 * g);
        if (c.b < 0.5) { a = earth * (0.8 + 0.5 * fine) * (1.0 - 0.35 * exp(-pow((x - 0.85) * 2.6, 2.0))); a = mix(a, a * vec3(0.8, 1.1, 0.6), smoothstep(H - 0.6, H + 0.8, x + g)); }
        else {
            a = vec3(0.075, 0.073, 0.078) * (0.72 + 0.5 * g) * (0.75 + 0.5 * big) + (fine - 0.5) * 0.028; float jx = u.y / 7.0 + (big - 0.5) * 1.2, seam = smoothstep(0.012, 0.004, abs(fract(jx) - 0.5) - 0.004) * step(0.35, fract(floor(jx) * 0.618 + step(0.0, u.x) * 0.37)), patch_ = step(0.80, fract(dot(floor(vec2(u.x * 0.53, u.y * 0.32)), vec2(0.37, 0.618)))); // what goes by under the eye: tar in the seams, mended holes
            a *= (1.0 - 0.45 * seam * exp(-far * 0.03)) * (1.0 - 0.24 * patch_ * smoothstep(0.35, 0.55, g)); a *= 1.0 - 0.20 * exp(-pow((abs(lane - mid) - 0.78) * 2.4, 2.0)); // worn tracks
            float w = fwidth(u.x) + 0.012, wear = smoothstep(0.28, 0.5, g * 0.6 + fine * 0.5) * c.g * 0.9;
            float edge = smoothstep(0.07 + w, 0.07 - w * 0.5, abs(x - H + 0.35)), dash = step(fract(u.y / (c.b > 1.5 ? 6.0 : 9.0)), 0.36);
            float centre = c.b > 1.5 ? smoothstep(0.06 + w, 0.06 - w * 0.5, abs(x - 0.14)) : smoothstep(0.07 + w, 0.07 - w * 0.5, x) * dash;
            float lanes = c.b > 1.5 ? smoothstep(0.06 + w, 0.06 - w * 0.5, abs(x - H * 0.5)) * dash : 0.0;
            a = mix(a, vec3(0.62, 0.60, 0.55), max(edge, lanes) * wear); a = mix(a, vec3(0.70, 0.52, 0.20), centre * wear);
            float damp = smoothstep(0.66 - 0.45 * uWet, 0.80 - 0.42 * uWet, big * 0.7 + g * 0.3) * uWet; gloss = mix(0.16, 0.85, damp); a *= mix(1.0, 0.62, damp);
            float verge = smoothstep(H + 0.02, H + 0.35, x + (g - 0.5) * 0.35); // the shoulder is made of what lies beside it; the pan is the one World::biome describes
            float pan = smoothstep(1050.0, 760.0, length(vec2((p.x + 4700.0) * 0.85, p.z - 1500.0))); a = mix(a, mix(earth, vec3(0.50, 0.45, 0.43), pan * 0.85), verge); gloss *= 1.0 - verge;
            N = normalize(N + vec3(g - 0.5, 0.0, fine - 0.5) * (0.10 + 0.10 * uRain) * damp * smoothstep(90.0, 5.0, far)); }
    } else if (k > 0.78 && k < 0.83) { // water
        vec2 q = p.xz * 0.045; float a1 = texture(uNoise, q + uTime * vec2(0.010, 0.006)).r, a2 = texture(uNoise, q * 3.1 - uTime * vec2(0.016, 0.011)).r, a3 = texture(uNoise, q * 9.0 + uTime * 0.03).r;
        float calm = 1.0 / (1.0 + far * 0.012); N = normalize(vec3((a1 - 0.5) * 0.5 + (a2 - 0.5) * 0.35, 1.0, (a2 - 0.5) * 0.5 + (a3 - 0.5) * 0.4) * vec3(calm, 1.0, calm)); gloss = 1.6; glow = vec3(0.30, 0.20, 0.17) * smoothstep(0.66, 0.74, a3 * 0.5 + a2 * 0.5) * 0.35 * calm;
    } else if (k > 0.62 && k < 0.72) { // painted fronts, paving and signs
        float layer = floor(k * 255.0 + 0.5) - 160.0; vec4 t = texture(uWalls, vec3(u, layer)); vec3 s = t.rgb;
        if (layer > 15.5 && layer < 19.5) { bool tube = layer < 17.5; o = vec4(film(mix(s * (tube ? 0.25 + (3.2 - 2.0 * uDay) * t.a : 0.75 + t.a), fog.rgb, fog.a)), 1.0); return; }
        a *= s; if (layer == 13.0) { float g = texture(uNoise, p.xz * 0.013).r; gloss = 0.7 * smoothstep(0.62 - 0.4 * uWet, 0.8 - 0.4 * uWet, g) * uWet; a *= 1.0 - 0.3 * gloss; }
        else if (t.a > 0.02) { vec2 cell = floor(u * 4.0); float h = hash(cell + layer), far2 = smoothstep(0.5, 1.6, max(fwidth(u.x), fwidth(u.y)) * 4.0);
            float on = mix(step(0.56, h), 0.42, far2); if (layer == 7.0) on = 1.0; vec3 tone = mix(vec3(1.0, 0.62, 0.28), vec3(0.72, 0.85, 1.0), step(0.86, h)); tone = mix(tone, vec3(0.45, 0.85, 1.0), step(0.96, h));
            float room = 0.75 + 0.5 * fract(u.y * 4.0); glow = tone * tone * on * t.a * room * (0.30 + 0.45 * fract(h * 37.0)) * (0.7 + 0.6 * s) * (1.0 - 0.86 * uDay); gloss = t.a * 0.9; a *= 1.0 - 0.6 * t.a; }
    } else if (k > 0.55 && k < 0.62) { a = texture(uArt, u).rgb * 1.5; glow = a * 0.3; }
    else if (k > 0.45 && k < 0.55) gloss = 0.45;
    vec3 l = light(a, N, p, gloss, 1.0) + glow; o = vec4(film(mix(l, fog.rgb, fog.a)), 1.0); })";
inline const char* kCarV = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; layout(location=3) in vec2 aU;
invariant gl_Position; uniform mat4 uVP, uM; out vec3 p, n, q, on; out vec4 c; out vec2 uv;
uniform vec3 uLeaf; /* side, turn, half width: a door drawn on its own */ uniform vec4 uDoor; uniform float uHurt, uWorn; uniform vec4 uDent[10]; // where the metal went in, and how far
void main() { q = aP; uv = aU; on = aN; c = aC; float hurt = 0.0; vec3 at = aP, turned = aN;
    if (uHurt > 0.0) { for (int i = 0; i < 10; ++i) { vec3 d = aP - uDent[i].xyz, way = -normalize(vec3(uDent[i].x * 0.9, 0.12, uDent[i].z)); d.y *= 0.6;
            float e = uDent[i].w * exp(-dot(d, d) * 5.0), into = dot(way, aN) * e; hurt += e; at += way * e * 0.34; turned += d * (into * 4.2); }
        vec3 fold = sin(aP.yzx * vec3(23.0, 17.0, 19.0) + aP.zxy * vec3(11.0, 13.0, 9.0)); at += fold * hurt * 0.032; turned = normalize(turned + fold.zxy * hurt * 0.75); }
    if (aC.a < 0.3) c.rg = vec2(hurt, min(0.56, hurt * 0.66 + uWorn * 0.37)); /* paint and glass have their colour from the shader, so there is room */ else if (aC.a > 0.85 && aC.a < 0.95 && hurt > 0.5) c.rgb *= 0.03; // a lamp that is out
    if (uLeaf.y > 0.0) { float s = sin(uLeaf.y), k = cos(uLeaf.y); vec2 d = vec2(at.x * uLeaf.x - uLeaf.z, at.z - uDoor.y), m = vec2(turned.x * uLeaf.x, turned.z);
        at.x = (uLeaf.z + d.x * k + d.y * s) * uLeaf.x; at.z = uDoor.y + d.y * k - d.x * s; turned.x = (m.x * k + m.y * s) * uLeaf.x; turned.z = m.y * k - m.x * s; }
    p = (uM * vec4(at, 1.0)).xyz; n = mat3(uM) * turned; gl_Position = uVP * vec4(p, 1.0); })";
// Only how far away the body is, wheel arches cut out
inline const char* kCarDepthF = R"(#version 330 core
in vec3 q; in vec4 c; uniform vec4 uAxle; uniform vec4 uDoor; // the door's side (twice that when it is the door being drawn), and from where to where along the car and how high
bool elsewhere() { if (uDoor.x == 0.0) return false; bool door = q.x * sign(uDoor.x) > 0.42 && q.z > uDoor.y && q.z < uDoor.z && q.y > -0.24 && q.y < uDoor.w; return door != (abs(uDoor.x) > 1.5); }
void main() { if (elsewhere()) discard; if (c.a < 0.1 && abs(q.x) > uAxle.w + 0.195 && length(vec2(min(abs(q.z - uAxle.x), abs(q.z - uAxle.y)), q.y - uAxle.z)) < uAxle.w) discard; })";
// aC.a: 0 painted body, 0.25 glass, 0.4 plain, 0.5 plain and glossy (or a wheel at speed, when uFast is 1), 0.75 matt,
// 0.9 lit from inside, 1 metal
inline const char* kCarF =
    R"(in vec3 p, n, q, on; in vec4 c; in vec2 uv; out vec4 o; uniform vec4 uAxle; uniform float uLit, uFast, uHue; uniform vec3 uRim; uniform vec4 uSwap; /* a door from another car: its colour; -1 left, 1 right, 0 both, 9 neither */ uniform sampler2D uArt; uniform sampler2DArray uWalls;
uniform vec4 uDoor; // the door's side (twice that when it is the door being drawn), and from where to where along the car and how high
bool elsewhere() { if (uDoor.x == 0.0) return false; bool door = q.x * sign(uDoor.x) > 0.42 && q.z > uDoor.y && q.z < uDoor.z && q.y > -0.24 && q.y < uDoor.w; return door != (abs(uDoor.x) > 1.5); }
vec3 repaint(vec3 a) { float s = sin(uHue), k = cos(uHue); vec3 w = vec3(0.57735); return max(a * k + cross(w, a) * s + w * dot(w, a) * (1.0 - k), 0.0); }
// Sun, stones and walls: the colour goes first, then the paint, then the metal under it
vec3 broken(vec3 a) { return mix(a, vec3(0.34, 0.38, 0.40), step(0.36, c.r) * step(abs(sin(q.x * 9.0 + q.y * 14.0 + 3.0 * sin(q.z * 7.0 + q.y * 5.0))), 0.09)); }
float line(float d, float w) { float f = fwidth(d) + 0.0015; return smoothstep(w + f, w - f * 0.3, abs(d)); }
void main() { if (elsewhere()) discard; gPen = uPen > 1.0 ? n * 0.42 + vec3(0.0, q.y * 0.02, 0.0) : q; vec3 N = normalize(n), v = normalize(uEye - p), O = normalize(on), a = c.rgb, glow = vec3(0.0); float gloss = 0.0, k = c.a, y = q.y + 0.48;
    if (k > 0.85 && k < 0.95) { o = vec4(film(air(a * (a.r > a.g * 4.0 ? 0.4 + 1.6 * uLit : 1.0), p)), 1.0); return; }
    if (uHue < -50.0 && k > 0.35) a = vec3(dot(a, vec3(0.14, 0.12, 0.10))); // police: plain steel, no gold
    if (uRim.x + uRim.y + uRim.z > 0.0 && k > 0.35 && max(a.r, max(a.g, a.b)) > 0.05) glow = uRim * (0.35 + 0.65 * smoothstep(0.10, 0.30, length(q.yz)));
    if (k < 0.1) { // the painted body
        float dz = min(abs(q.z - uAxle.x), abs(q.z - uAxle.y)), arch = length(vec2(dz, q.y - uAxle.z)); if (abs(q.x) > uAxle.w + 0.195 && arch < uAxle.w) discard; if (!gl_FrontFacing) { // dark, or through an open door: board and cloth, an arm rest, a pocket along the bottom
            if (uDoor.x == 0.0) a = vec3(0.004); else a = (y > 0.93 ? vec3(0.030, 0.036, 0.048) : abs(y - 0.70) < 0.028 || y < 0.42 ? vec3(0.032, 0.026, 0.026) : vec3(0.150, 0.082, 0.050)) * mix(0.10, 0.62, uDay) * (0.7 + 0.3 * N.y * N.y); o = vec4(film(air(a, p)), 1.0); return; }
        float worn = texture(uNoise, vec2(q.z + q.x * 0.7, q.y * 1.4 - q.x * 0.5) * 0.43).r + c.g; // read first, while there is room: this chip has little
        bool flank = abs(O.x) > 0.45, swapped = flank && q.x * uSwap.w >= 0.0 && uSwap.w < 5.0;
#if defined(FINCH)
        gloss = 0.9; vec3 plum = vec3(0.135, 0.030, 0.200), pink = vec3(0.80, 0.075, 0.30), gold = vec3(0.86, 0.50, 0.035); if (uv.y > 0.5) {
            float v = uv.x, x = uv.y - 1.0; bool screen = q.z < -0.10 || q.z > 1.68, facing = screen && O.y > 0.25, solid = v < 0.10 || v > 0.93 || O.y > 0.72 || (x > 0.84 && ((q.z > -0.48 && q.z < -0.37) || (q.z > 0.60 && q.z < 0.72) || q.z > 1.50)) || (q.z < -0.10 && q.z > -0.20);
            if (facing) solid = x > 0.93 || q.z < -0.79 || q.z > 1.79 || (q.z < -0.10 && q.z > -0.15);
            if (solid) a = O.y > 0.7 && q.z < 1.0 - 0.25 * abs(q.x) ? pink : plum; else { a = broken(vec3(0.014, 0.018, 0.028)); gloss = 1.0; } }
        else { a = plum; if (flank && q.x < 0.0 && q.z > -0.55 && q.z < 0.66) a = y > 0.47 && y < 0.60 ? gold * 0.85 : vec3(0.52, 0.50, 0.43); // her uncle's
            if (flank) { float i = clamp(floor((0.781 - y) / 0.072), 0.0, 3.0), sweep = q.z + (y - 0.5) * 0.9; // the bars of a finch's wing, longer towards the tail
                a = mix(a, gold, smoothstep(0.021, 0.017, abs(y - 0.745 + 0.072 * i)) * step(0.72 + 0.13 * i, sweep) * step(0.66, q.z)); }
            if (O.y > 0.6 && y > 0.5 && q.z < -0.86) a = mix(a, pink, smoothstep(0.045, 0.040, abs(abs(q.x) - 0.13)));
            if (worn > 0.95) a = worn < 1.02 ? vec3(0.24, 0.23, 0.22) : vec3(0.17, 0.062, 0.024); if (y < 0.27) { a = vec3(0.016); gloss = 0.15; }
            if (flank && y > 0.20) a *= 1.0 - 0.8 * min(line(q.z + 0.56, 0.004) + line(q.z - 0.67, 0.004), 1.0);
            if (abs(O.y) > 0.6 && y > 0.6) a *= 1.0 - 0.7 * min(line(abs(q.x) - 0.66, 0.004) * step(q.z, -0.9), 1.0); } }
#elif defined(PLAIN)
        gloss = 0.9; if (uv.y > 0.5) { // above the belt: glass, cut out of a cream roof
            float v = uv.x, x = uv.y - 1.0; bool screen = q.z < -0.22 || q.z > 1.20, facing = screen && O.y > 0.25, solid = v < 0.10 || v > 0.93 || O.y > 0.72 || (x > 0.84 && ((q.z > -0.52 && q.z < -0.40) || (q.z > 0.42 && q.z < 0.52) || q.z > 1.12)) || (q.z < -0.22 && q.z > -0.32);
            if (facing) solid = x > 0.93 || q.z < -0.81 || q.z > 1.55 || (q.z < -0.22 && q.z > -0.27);
            if (solid) a = worn > 0.95 ? vec3(0.20, 0.10, 0.06) : vec3(0.60, 0.54, 0.42); else { a = broken(vec3(0.014, 0.018, 0.028)); gloss = 1.0; } }
        else { a = repaint(vec3(0.72, 0.40, 0.035)); if (swapped && q.z > -0.56 && q.z < 0.46) a = uSwap.rgb;
            if (O.y > 0.6 && y > 0.6 && q.z < -0.7) a = mix(a, vec3(0.022, 0.020, 0.020), smoothstep(0.052, 0.046, abs(fract((q.z + 9.0) / 0.30) * 0.30 - 0.055)));
            if (worn > 0.95) a = worn < 1.02 ? vec3(0.24, 0.23, 0.22) : vec3(0.17, 0.062, 0.024); if (y < 0.42) { a = vec3(0.020, 0.018, 0.018); gloss = 0.15; }
            if (flank && y > 0.24) a *= 1.0 - 0.8 * min(line(q.z + 0.56, 0.004) + line(q.z - 0.46, 0.004), 1.0);
            if (abs(O.y) > 0.6 && y > 0.6) a *= 1.0 - 0.7 * min(line(abs(q.x) - 0.60, 0.004) * step(q.z, -0.9), 1.0); } }
#else
        float u = (q.z + 2.2) / 4.4; vec3 sideC = texture(uArt, vec2(q.x < 0.0 ? u : 1.0 - u, (q.x < 0.0 ? 0.0 : 0.25) + (1.0 - y / 1.1) * 0.25)).rgb, topC = texture(uArt, vec2(u, 0.5 + (q.x + 0.9625) / 1.925 * 0.4375)).rgb;
        a = mix(sideC, topC, smoothstep(0.55, 0.72, abs(O.y) + (y > 0.96 ? 0.2 : 0.0))); gloss = 0.9;
        if (uHue > -50.0) a = repaint(a); else { // police: midnight blue, pale doors, and a woven band down the side
            bool door = flank && q.z > -0.66 && q.z < 0.62; a = door || (abs(O.y) > 0.6 && y > 1.0) ? vec3(0.62, 0.61, 0.57) : vec3(0.010, 0.022, 0.075);
            if (flank && y > 0.42 && y < 0.56) { float h = (y - 0.42) / 0.14, tooth = abs(fract(q.z * 5.0) * 2.0 - 1.0); a = tooth > h ? vec3(0.85, 0.42, 0.02) : vec3(0.010, 0.012, 0.03); } }
        if (swapped && y > 0.235 && y < 0.86 && q.z > -0.60 - (y - 0.5) * 0.12 && q.z < 0.66) a = uSwap.rgb;
        if (worn > 0.95) a = worn < 1.02 ? vec3(0.24, 0.23, 0.22) : vec3(0.17, 0.062, 0.024);
        a *= 1.0 - 0.85 * smoothstep(0.405, 0.385, arch) * step(0.55, abs(q.x)); // arch lip
        if (flank && y < 0.86) { float cut = line(q.z + 0.60 + (y - 0.5) * 0.12, 0.004) + line(q.z - 0.66, 0.004) + line(y - 0.235, 0.004) * step(-0.62, q.z) * step(q.z, 0.66); a *= 1.0 - 0.8 * min(cut, 1.0);
            vec2 h = abs(vec2(q.z - 0.50, y - 0.735)) - vec2(0.065, 0.010); float hd = length(max(h, 0.0)); a = mix(a, vec3(0.012), smoothstep(0.012, 0.006, hd));
            for (int i = 0; i < 3; ++i) { vec2 s = vec2(q.z + 0.80 - 0.055 * float(i) + (y - 0.6) * 0.35, y - 0.60); a = mix(a, vec3(0.008), smoothstep(0.016, 0.012, abs(s.x)) * smoothstep(0.085, 0.078, abs(s.y))); } } // three gills behind the front wheel
        if (abs(O.y) > 0.6 && y < 0.95) { float cut = line(q.z + 0.98, 0.004) + line(abs(q.x) - 0.70 - 0.06 * smoothstep(-2.0, -1.0, q.z), 0.004) * step(q.z, -0.98) * step(-1.98, q.z) + line(q.z - 1.92, 0.004); a *= 1.0 - 0.75 * min(cut, 1.0); vec2 b = abs(vec2(abs(q.x) - 0.36 - (q.z + 1.3) * 0.1, q.z + 1.42)); a = mix(a, vec3(0.006) + 0.03 * step(0.5, fract(q.z * 22.0)), smoothstep(0.075, 0.068, b.x) * smoothstep(0.15, 0.142, b.y)); }
        if (y < 0.225) { a = vec3(0.012); gloss = 0.12; }
        if (q.z < -1.62 && y > 0.40) { // lamps: a long almond with a bright brow and a round heart
            vec2 e = vec2(abs(q.x) - 0.615, (y - 0.575) * 1.0 - (abs(q.x) - 0.6) * 0.22); float w = length(vec2(e.x / 0.215, e.y / 0.056)); if (w < 1.12) { a = vec3(0.010); gloss = 1.0; if (w < 1.0) { a = vec3(0.09, 0.08, 0.075); float heart = length(vec2(e.x + 0.035, e.y * 1.05)); glow = vec3(1.0, 0.86, 0.62) * (2.6 * smoothstep(0.050, 0.030, heart) + 0.30) + vec3(1.0, 0.45, 0.10) * 1.6 * smoothstep(0.012, 0.004, abs(e.y - 0.034 + e.x * e.x)) ; } } }
        if (q.z < -1.93) { if (y > 0.26 && y < 0.43 && abs(q.x) < 0.56 - (0.43 - y) * 0.5) { vec2 g = fract(vec2(q.x * 15.0 + step(0.5, fract(y * 15.0)) * 0.5, y * 30.0)) - 0.5; a = vec3(0.004) + 0.045 * smoothstep(0.30, 0.42, length(g)); gloss = 0.05; } if (y > 0.455 && y < 0.485 && abs(q.x) < 0.33) { a = vec3(0.006); gloss = 0.1; } }
        if (q.z > 1.98 && y > 0.655 && y < 0.79 && abs(q.x) < 0.80 && O.z > 0.3) { a = vec3(0.008); gloss = 0.7; float x = abs(q.x); if (y > 0.685 && y < 0.755) { float bar = step(0.5, fract(x * 13.0 - (y - 0.72) * 5.0)); glow = vec3(1.0, 0.012, 0.006) * (0.45 + 2.2 * uBrake) * (x > 0.30 ? 0.35 + 0.9 * bar : 0.0) + vec3(1.0, 0.03, 0.01) * 0.9 * smoothstep(0.006, 0.002, abs(y - 0.690)); } }
        if (q.z > 2.0 && y < 0.46) { a = vec3(0.014); gloss = 0.1; } }
#endif
    else if (k > 0.45 && k < 0.55 && uFast > 0.5) { float r = length(q.yz), t = atan(q.z, q.y); a *= 0.55 + 0.35 * sin(r * 95.0) * 0.3 + 0.25 * texture(uNoise, vec2(r * 2.3, t * 0.03)).r; gloss = 0.35; if (!gl_FrontFacing) a *= 0.3; }
    else { if (k < 0.3) { gloss = 1.0; // glass: seats and a wheel as shadows inside, a painted band on the screen
            float seat = smoothstep(0.04, 0.0, abs(abs(q.x) - 0.34) - 0.15) * smoothstep(1.09, 1.05, y) * step(0.1, q.z) * step(q.z, 0.75); a = vec3(0.014, 0.016, 0.024) + vec3(0.030, 0.020, 0.024) * seat; a = broken(a); if (y > 1.165 && q.z < 0.0) { a = vec3(0.03, 0.24, 0.25); gloss = 0.5; } }
        else if (k > 0.62 && k < 0.72) { a *= texture(uWalls, vec3(uv, floor(k * 255.0 + 0.5) - 160.0)).rgb; glow = a * 0.12; gloss = 0.5; }
        else if (k > 0.95) gloss = 0.75; else if (k > 0.45 && k < 0.6) gloss = 0.55; }
    float under = smoothstep(-0.55, 0.05, q.y); vec3 l = light(a, N, p, 0.0, mix(0.35, 1.0, under)); float f = pow(1.0 - max(dot(N, v), 0.0), 5.0); vec3 r = reflect(-v, N);
    if (gloss > 0.0) { vec3 env = mix(vec3(0.028, 0.024, 0.032), mirror(r), smoothstep(-0.10, 0.06, r.y)); vec3 tint = k > 0.95 ? a * 3.0 : vec3(1.0); l += env * tint * gloss * (0.075 + 0.925 * f) * (k > 0.95 ? 3.2 : 1.35);
        l += lampShine(p, r) * gloss * 0.55;
        vec3 h = normalize(v + normalize(vec3(uSun.x, 0.12, uSun.z))); l += vec3(1.0, 0.5, 0.25) * (1.0 - uNight) * smoothstep(0.55, 0.75, pow(max(dot(N, h), 0.0), 60.0)) * gloss * 0.55; }
    l += mix(vec3(0.42, 0.24, 0.30), vec3(0.20, 0.22, 0.42), uNight) * pow(1.0 - max(dot(N, v), 0.0), 3.0) * 0.16 * under; // a drawn rim of light
    o = vec4(film(air(l + glow, p)), 1.0); })";
// Marks and smoke. Smoke covers a lot of screen, so its light is worked out at the corners only.
inline const char* kFxV =
    R"(layout(location=0) in vec3 aP; layout(location=1) in vec4 aC; layout(location=2) in vec2 aU;
uniform mat4 uVP; uniform float uSoft; out vec3 p, l; out vec4 c; out vec2 u;
void main() { p = aP; c = aC; u = aU; vec3 q = vec3(0.010); if (uSoft > 0.5) { q = light(vec3(0.62), vec3(0.0, 1.0, 0.0), p, 0.0, 1.0); vec3 back = (uCar * vec4(0.0, 0.2, 2.3, 1.0)).xyz - p; q = (q + vec3(1.0, 0.08, 0.04) * (0.04 + 0.35 * uBrake) / (0.6 + dot(back, back))) * c.b; }
    else if (c.r + c.g + c.b > 0.0) q = light(c.rgb, vec3(0.0, 1.0, 0.0), p, 0.0, 1.0); // paint on the road, not a shadow
    l = film(air(q, p)); gl_Position = uVP * vec4(aP, 1.0); })";
inline const char* kFxF = R"(#version 330 core
in vec3 p, l; in vec4 c; in vec2 u; out vec4 o; uniform float uSoft; uniform sampler2D uNoise;
void main() { if (uSoft > 2.5) { o = c; return; } // drawn strokes: flat colour
    if (uSoft > 1.5) { float d = length(u); if (d > 1.0) discard; float g = (1.0 - d); o = vec4(c.rgb * (g * g * g * 0.55 + smoothstep(0.16, 0.05, d) * 0.6 * c.a), 1.0); return; }
    if (uSoft < 0.5) { o = vec4(l, c.a * smoothstep(1.0, 0.55, abs(u.x)) * (0.55 + 0.6 * texture(uNoise, p.xz * 1.7).g)); return; }
    // Drawn smoke: a new drawing ten times a second, two tones, a pen line round it. It thins by being eaten away, not by fading.
    float r = length(u); if (r > 1.35) discard; float g = texture(uNoise, u * 0.13 + c.rg).r - 0.5, e = r + g * 0.95, rim = mix(0.10, 0.80, smoothstep(0.0, 0.22, c.a)), w = fwidth(e) + 0.02;
    float body = smoothstep(rim + w, rim - w, e), lit = step(0.0, u.y * 0.55 - u.x * 0.25 + g * 1.3 + 0.10), line = smoothstep(rim - 0.05 - w, rim - 0.05, e);
    vec3 k = l * mix(vec3(0.46, 0.38, 0.60), vec3(1.14, 1.05, 1.0), lit); o = vec4(mix(k, vec3(0.022, 0.014, 0.034), line * 0.75), body * clamp(0.30 + c.a * 1.9, 0.0, 0.88)); })";
inline const char* kHudV = R"(#version 330 core
layout(location=0) in vec2 aP; layout(location=1) in vec2 aU; layout(location=2) in vec4 aC; layout(location=3) in vec4 aQ; layout(location=4) in vec2 aM;
uniform vec2 uSize; out vec2 u; out vec4 c, q; flat out vec2 m;
void main() { u = aU; c = aC; q = aQ; m = aM; gl_Position = vec4(aP / uSize * vec2(2.0, -2.0) + vec2(-1.0, 1.0), 0.0, 1.0); })";
// The boards are made by the same hands as the town: ink dragged across with a dry brush, sign paint, torn paper, and
// letters printed with not quite enough on the block. uInk: r clouds, g bristles (long in x), b grain.
inline const char* kHudF = R"(#version 330 core
in vec2 u; in vec4 c, q; flat in vec2 m; out vec4 o; uniform sampler2D uFont, uInk; uniform float uPx;
void main() {
    float a = c.a * (u.x < 0.0 ? 1.0 : texture(uFont, u).r); vec3 rgb = c.rgb;
    if (m.x > 0.5) {
        vec2 at = q.xy, off = vec2(m.y * 0.371, m.y * 0.713);
        float cloud = texture(uInk, at / 210.0 + off).r, grain = texture(uInk, at / 64.0 + off).b;
        if (m.x < 1.5) { // letters
            a *= 1.0 - 0.42 * smoothstep(22.0, 60.0, q.z) * smoothstep(0.66, 0.84, grain * 0.7 + cloud * 0.4); // small ones are printed whole: they are there to be read
        } else {
            float small = clamp(q.w / 26.0, 0.18, 1.0), wob = texture(uInk, vec2(at.x / 120.0, m.y * 0.37)).r, wob2 = texture(uInk, vec2(at.x / 120.0, m.y * 0.37 + 0.43)).r;
            float fine = texture(uInk, at / 40.0 + off).b - 0.5;
            float sway = (wob - 0.5) * 5.0, bristle = texture(uInk, vec2(at.x / 620.0, (at.y + sway) / 230.0) + off).g, hair = texture(uInk, vec2(m.y * 0.19, (at.y + sway) / 230.0 + off.y)).g;
            float edge, ends;
            if (m.x < 2.5) { // sign paint: full in the middle, dry where the brush came down and left
                edge = min(at.y - (wob * 3.4 - 0.9) * small, q.w - at.y - (wob2 * 3.4 - 0.9) * small) + fine * 1.6 * small;
                ends = min(at.x, q.z - at.x) - (hair * 9.0 - 1.5) * min(small, q.z / 60.0) + fine * 2.0 * small;
                a *= 1.0 - 0.50 * small * smoothstep(0.62, 0.86, bristle) * smoothstep(0.25, 0.60, cloud);
                rgb *= 0.90 + 0.20 * cloud + 0.10 * (bristle - 0.5);
            } else if (m.x < 3.5) { // a wash of ink, dragged out until the brush ran dry
                edge = min(at.y - wob * 5.0, q.w - at.y - wob2 * 5.0) + fine * 2.4;
                float run = min(at.x, q.z - at.x), dry = 1.0 - smoothstep(0.0, 74.0, run);
                ends = run - hair * 26.0 + fine * 5.0;
                a *= 1.0 - dry * smoothstep(0.42, 0.66, bristle) * 0.85;
                a *= 0.93 + 0.14 * cloud; a = min(a + 0.12 * c.a * (1.0 - smoothstep(1.0, 7.0, edge)), 1.0); // ink gathers at the edge
                rgb += vec3(0.028, 0.022, 0.040) * smoothstep(0.45, 0.75, bristle);
            } else if (m.x > 4.5) { // a round pool of ink, the brush taken once about it
                float l = length(at), ring = texture(uInk, vec2(0.37, (l + sway) / 230.0) + off).g; small = clamp(q.z / 60.0, 0.12, 1.0);
                edge = q.z - l - (cloud * 7.0 - 1.5) * small + fine * 3.0 * small; ends = edge;
                a *= 1.0 - 0.7 * small * smoothstep(q.z * 0.86, q.z, l) * smoothstep(0.50, 0.72, ring); a *= 0.94 + 0.12 * cloud;
            } else { // torn paper: its white core shows along the tear
                float tear = texture(uInk, at / 150.0 + off).r * 5.0 + fine * 2.2;
                edge = min(min(at.y, q.w - at.y), min(at.x, q.z - at.x) - 1.0) - tear * small + 0.8; ends = edge;
                rgb *= mix(0.93 + 0.10 * cloud + 0.05 * fine, 1.10, 1.0 - smoothstep(0.6, 2.6, edge));
            }
            a *= clamp(edge * uPx + 0.5, 0.0, 1.0) * clamp(ends * uPx + 0.5, 0.0, 1.0);
        }
    }
    o = vec4(rgb, a);
})";
