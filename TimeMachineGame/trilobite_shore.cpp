// Trilobite Shore - raylib 5.x
// Controls: drag = look around, wheel = zoom, R = reset
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <cmath>
#include <vector>
#include <string>

using namespace std;

typedef vector<Vector2> Poly;

static float Hash(int x, int y) {
    unsigned n = x * 374761393u + y * 668265263u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return (n & 0xffffff) / 16777215.0f;
}
static float Noise(float x, float y) {
    int i = (int)floorf(x), j = (int)floorf(y);
    float u = x - i, v = y - j;
    u = u*u*(3 - 2*u); v = v*v*(3 - 2*v);
    return Lerp(Lerp(Hash(i,j), Hash(i+1,j), u), Lerp(Hash(i,j+1), Hash(i+1,j+1), u), v);
}
static float Fbm(float x, float y) { return Noise(x,y)*.57f + Noise(x*2.1f,y*2.1f)*.29f + Noise(x*4.3f,y*4.3f)*.14f; }
static float Smooth(float a, float b, float x) { x = Clamp((x-a)/(b-a), 0, 1); return x*x*(3 - 2*x); }

static Color Mix(Color a, Color b, float t) {
    return { (unsigned char)Lerp(a.r,b.r,t), (unsigned char)Lerp(a.g,b.g,t), (unsigned char)Lerp(a.b,b.b,t), 255 };
}
static Color Mul(Color a, float k) {
    return { (unsigned char)Clamp(a.r*k,0,255), (unsigned char)Clamp(a.g*k,0,255), (unsigned char)Clamp(a.b*k,0,255), 255 };
}

// Layout is traced in photo pixels (1344x756, horizon at y=180, eye height 5)
static Vector2 W(float u, float v, float h = 0) { float d = (5-h)*811/(v-180); return { (u-672)*d/811, -d }; }

// Signed distance to a polygon, positive inside
static float Sdf(const Poly &p, Vector2 q) {
    float d = 1e9f; bool in = false;
    for (size_t i = 0, j = p.size()-1; i < p.size(); j = i++) {
        Vector2 a = p[i], e = Vector2Subtract(p[j], a), w = Vector2Subtract(q, a);
        float t = Clamp(Vector2DotProduct(w,e)/Vector2DotProduct(e,e), 0, 1);
        d = fminf(d, Vector2Distance(w, Vector2Scale(e,t)));
        if ((p[i].y > q.y) != (p[j].y > q.y) && q.x < e.x*w.y/e.y + a.x) in = !in;
    }
    return in ? d : -d;
}

static Poly land;

static void Layout() {
    land = {{410,192},{520,215},{380,262},{445,292},{400,330},{350,390},{290,435},{255,480},{340,510},{470,570},{500,640},{570,700},{640,760}};
    for (auto &p : land) p = W(p.x, p.y);
    land.insert(land.end(), {{-.5f,-3},{-400,3},{-400,-340}});
}

// layout in PHOTO PIXELS (same as your land outline), so it sits where it shows on screen
static const float HILL_U0 = -150.0f;    // left: high point, just past the left edge of the view
static const float HILL_U1 = 560.0f;     // right: tapers to nothing where the near shelf begins
static void HillLayout() {}
// photo position (u across, v down) of a world point
static Vector2 HillUV(float x, float z) { float d = fmaxf(-z, 1.0f); return { x*811/d + 672, 180 + 5*811/d }; }
static float HillHeight(float x, float z, Color *col) {
    Vector2 p = HillUV(x, z);
    float t = (p.x - HILL_U0)/(HILL_U1 - HILL_U0);                         // 0 = left edge, 1 = shelf start
    if (t >= 1.0f || p.y < 200) return 0;                                  // nothing past the shelf or behind the cliffs
    float tc = fmaxf(t, 0.0f);
    float vf = Lerp(285.0f, 214.0f, powf(tc, .8f)) + (Fbm(p.x*.03f, 5.0f) - .5f)*10;   // front edge on screen
    if (p.y > vf) return 0;
    float across = Clamp((p.y - 205)/fmaxf(vf - 205, 1.0f), 0, 1);       // 0 at the cliff foot, 1 at the front edge
    float h = 2.6f*powf(1 - tc, 1.2f)                                      // highest at the left edge, only goes down to the right
            *(1 - Smooth(.3f, 1.0f, across))                               // and down toward the beach
            *Smooth(0, .05f, 1 - t);
    h += ((Fbm(x*.35f, z*.35f) - .5f)*.3f + (Noise(x*1.3f, z*1.3f) - .5f)*.1f)*Smooth(0, .3f, h);
    h = fmaxf(h, 0);
    if (col) {
        float t1 = Fbm(x*.9f, z*.9f), t2 = Fbm(x*2.7f + 5, z*2.7f);
        Color peb = Mix(Color{142,128,110,255}, Color{170,150,125,255}, t1);
        peb = Mix(peb, Color{150,112,92,255}, Smooth(.55f, .75f, t2)*.5f);
        peb = Mix(peb, Color{95,88,80,255}, Smooth(.6f, .8f, Fbm(x*3.1f, z*3.1f + 9))*.6f);
        float sandy = Smooth(.6f, 1.0f, across) + Smooth(.85f, 1.0f, t);
        *col = Mix(peb, Color{196,170,135,255}, Clamp(sandy, 0, 1)*.85f);
    }
    return h;
}

static float Ground(float x, float z, Color *col) {
    Vector2 q = { x + (Fbm(x*.7f,z*.7f)-.5f)*1.4f, z + (Fbm(x*.7f+9,z*.7f)-.5f)*1.4f };
    float l = Sdf(land, q), far = Smooth(14, 60, -z);
    float y = l > 0 ? fminf(l*.12f, .35f + far*.6f) : -fminf(-l*(.2f + far*.2f), .55f + far*3);
    y += sinf((x*.5f - z)*11 + Fbm(x,z)*5)*.018f;
    Color c = y < 0 ? Color{182,174,136,255} : Color{201,169,130,255};
    Color hc; float hh = HillHeight(x, z, &hc);
    if (hh > 0) { y += hh; c = Mix(c, hc, Smooth(0, .25f, hh)); }   // the sand hill
    if (col) *col = c;
    return y;
}

// Triangle soup with baked lighting
struct Builder {
    vector<float> pos, uv; vector<unsigned char> col;
        void Vert(Vector3 p, Color c, float u = 0, float v = 0) {
        pos.insert(pos.end(), {p.x,p.y,p.z}); uv.insert(uv.end(), {u,v});
        col.insert(col.end(), {c.r,c.g,c.b,c.a});
    }
    void Tri(Vector3 a, Vector3 b, Vector3 c, Color k, bool up = false) {
        Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b,a), Vector3Subtract(c,a)));
        if (up ? n.y < 0 : Vector3DotProduct(n, Vector3Subtract({0,5,0}, a)) < 0) n = Vector3Negate(n);
        float light = .5f + .6f*fmaxf(0, Vector3DotProduct(n, Vector3Normalize({.25f,.8f,.5f})));
        Vert(a, Mul(k,light)); Vert(b, Mul(k,light)); Vert(c, Mul(k,light));
    }
    //Lumpy ellipsoid: boulders, shells, pebbles, trilobite parts
    void Blob(Vector3 o, Vector3 r, Color k, float rough = 0, float yaw = 0, int N = 14, int M = 9) {
        auto P = [&](int i, int j) {
            float a = (i%N)*2*PI/N, b = j*PI/M - PI/2;
            float m = 1 + (Noise((i%N)*.9f + o.x*7, j*.9f + o.z*7) - .5f)*rough;
            Vector3 v = { cosf(b)*cosf(a)*r.x*m, sinf(b)*r.y*m, cosf(b)*sinf(a)*r.z*m };
            return Vector3Add(o, Vector3RotateByAxisAngle(v, {0,1,0}, yaw));
        };
        for (int i = 0; i < N; i++) for (int j = 0; j < M; j++) {
            Tri(P(i,j), P(i+1,j), P(i+1,j+1), k);
            Tri(P(i,j), P(i+1,j+1), P(i,j+1), k);
        }
    }
    Model Upload() {
        Mesh m = {};
        m.vertexCount = (int)pos.size()/3; m.triangleCount = m.vertexCount/3;
        m.vertices = (float*)MemAlloc(pos.size()*sizeof(float));
        m.texcoords = (float*)MemAlloc(uv.size()*sizeof(float));
        m.colors = (unsigned char*)MemAlloc(col.size());
        copy(pos.begin(), pos.end(), m.vertices);
        copy(uv.begin(), uv.end(), m.texcoords);
        copy(col.begin(), col.end(), m.colors);
        UploadMesh(&m, false);
        return LoadModelFromMesh(m);
    }
};

// =================== WATER v2: waves that lean forward and curl, breaking white water, colour ===================
// REPLACES the whole old water block (from the line "// =================== WATER: waves, white water and colour (v1)" down to
// "// =================== end WATER"). Everything stays: the palette from your photo, the breaking across the bay, the foam that
// runs up the sand. New: the waves are taller in the surf, they lean forward and curl over into a lip just before they break,
// and the lip, the barrel and the wave faces are shaded to look 3D. Some waves are bigger than others.
// The vertex shader now moves the surface sideways as well as up (that is what makes the curl real geometry), and reads three things
// the new Terrain() puts in each water vertex: the distance from the beach (texcoord.y), which way the beach is (colour red+green),
// and a smoothed copy of the depth (colour blue). The knobs are the #define lines at the top of WATER_COMMON.
static const char *WATER_COMMON = R"(
// ---------------------------------------------------------------------------------------------------------------
// WATER v2: taller waves that lean forward and curl over into a lip before they break, plus breaking white water,
// a run-up of foam on the sand, and colour. This text is shared by the vertex shader (which moves the surface,
// now sideways as well as up) and the fragment shader (which colours it).
// ---------------------------------------------------------------------------------------------------------------
// ---- knobs ----
#define W_LEN       11.0   // crest-to-crest distance of the swell, in world units
#define W_SPEED     1.6    // how fast the crests travel toward the beach (units per second)
#define W_AMP       1.0    // wave height: 0 = flat sea, 1 = default, 1.5 = big. Out at sea this matches the old look.
#define W_CURL      1.0    // 0 = waves rise but do not lean or curl, 1 = default, 1.5 = big overhanging barrels
#define W_SETS      1.0    // 0 = every wave the same size, 1 = some waves (and some stretches of a crest) are bigger
#define CURL_B      4.0    // how hard the top of a wave leans forward (as a multiple of its height); the overhang starts near 3.5
#define BREAK_DEPTH 1.0    // water depth where the waves steepen and break (smaller = they break closer to the beach)
#define SHORE_HUG   20.0   // how far out the crests start to bend round and follow the beach
#define SHORE_PHASE 0.0    // slides all the crests in or out (world units)
#define SWASH_MAX   0.16   // how far up the beach the water runs (as ground height; the beach rises ~0.12 per unit)
#define FOAM_AMT    1.0    // 0 = no foam, 1 = default, 1.5 = a lot
#define GLITTER     1.0    // sun sparkle on the water: 0 = none

const float TWO_PI = 6.2831853;
const vec2  SWELL  = vec2(-0.34, 0.94);            // direction the open-sea swell travels (toward the viewer, a little left)
const vec3  SUN    = vec3(0.3563, 0.4581, -0.8144);
// ---- palette (taken from the photo) ----
const vec3 SHALLOW_C = vec3(0.62, 0.74, 0.66);     // clear shallows: sand showing through a green-grey tint
const vec3 LAGOON_C  = vec3(0.44, 0.67, 0.66);     // turquoise
const vec3 DEEP_C    = vec3(0.38, 0.52, 0.58);     // deeper blue-grey teal
const vec3 HAZE_C    = vec3(0.47, 0.58, 0.65);     // far sea fades to this soft blue-grey
const vec3 SKY_LOW   = vec3(0.54, 0.64, 0.72);     // what the water reflects low in the sky
const vec3 SKY_HIGH  = vec3(0.44, 0.60, 0.76);
const vec3 WET_SAND  = vec3(0.55, 0.44, 0.30);
const vec3 FOAM_C    = vec3(0.96, 0.97, 0.97);

// ---- noise ----
float whash(vec2 q) { return fract(sin(dot(q, vec2(127.1, 311.7))) * 43758.5); }
float wnoise(vec2 q) {
  vec2 i = floor(q);
  vec2 f = fract(q);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(whash(i), whash(i + vec2(1.0, 0.0)), f.x), mix(whash(i + vec2(0.0, 1.0)), whash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float wfbm(vec2 q) {
  return 0.55 * wnoise(q) + 0.28 * wnoise(q * 2.3 + vec2(7.0, 3.0)) + 0.17 * wnoise(q * 5.1 + vec2(1.0, 9.0));
}
vec2 wgrad(vec2 q) {  // slope of the noise (for ripples)
  float d = 0.08;
  float n0 = wnoise(q);
  return vec2(wnoise(q + vec2(d, 0.0)) - n0, wnoise(q + vec2(0.0, d)) - n0) / d;
}
float wcaustic(vec2 q, float t) {  // the bright net of light on the sand under shallow water
  float a = wnoise(q + vec2(t * 0.20, t * 0.13));
  float b = wnoise(q * 1.35 + vec2(5.2, 1.3) - vec2(t * 0.16, -t * 0.11));
  float l = 1.0 - smoothstep(0.0, 0.10, abs(a - b));
  return l * l;
}

// ---- the waves ----
// 'depth' is the real sea-floor depth (with its sand ripples: used for colour and the wet edge). 'dsm' is the same depth blurred smooth
// (no ripples): the waves' SHAPE uses that one, because leaning a wave forward multiplies every tiny wobble in its height.
// h = height of the surface, hc = how far the crest stands above the trough (used to lean the wave), ph = phase
// (crests at whole numbers), shoal = 0..1 build-up as the water gets shallow, s = 0..1 crest profile
struct Wv { float h; float hc; float ph; float shoal; float s; };

// a coordinate that is constant along a crest: in the open sea it follows the swell, near the beach it follows the shore
float waveCoord(vec2 x, float sh) {
  float sw = -(SWELL.x * x.x + SWELL.y * x.y);
  float w = 1.0 - smoothstep(SHORE_HUG * 0.3, SHORE_HUG, sh);
  float c = mix(sw, sh + SHORE_PHASE, w);
  return c + 2.5 * (wnoise(x * 0.045) - 0.5);
}

Wv waveAt(vec2 x, float sh, float dsm, float t) {
  Wv r;
  float c = waveCoord(x, sh);
  float ph = c / W_LEN + t * W_SPEED / W_LEN;                              // crests travel toward smaller c = toward the beach
  float al = SWELL.y * x.x - SWELL.x * x.y;                                // position along the crests
  float shoal = 1.0 - smoothstep(BREAK_DEPTH, BREAK_DEPTH + 1.8, dsm);     // waves grow and steepen as the water gets shallow
  float calm = 0.30 + 0.70 * smoothstep(BREAK_DEPTH - 0.45, BREAK_DEPTH + 0.05, dsm); // inside the break the lagoon is calmer
  float beach = smoothstep(0.3, 3.0, sh);                                  // and the waves die away at the beach
  // some waves are bigger than others, and a wave is bigger along some stretches of its crest (blended, so crests never tear)
  float pf = ph + 0.5;
  float wi = floor(pf);
  float wf = fract(pf);
  wf = wf * wf * (3.0 - 2.0 * wf);
  float va = wnoise(vec2(al * 0.06, wi * 3.7));
  float vb = wnoise(vec2(al * 0.06, (wi + 1.0) * 3.7));
  float sets = 1.0 + W_SETS * 1.1 * (mix(va, vb, wf) - 0.5);
  float amp = 0.085 * W_AMP * (1.0 + 6.5 * shoal) * calm * beach * sets;
  float th = TWO_PI * ph;
  float skew = 0.30 + 0.35 * shoal;
  float thp = th - skew * (1.0 - cos(th));                                 // steeper on the beach side than the sea side
  float s = 0.5 + 0.5 * cos(thp);
  float pk = 1.3 + 3.7 * shoal;                                            // sharper crests as they build
  float mean = 0.5 * pow(pk, -0.415);
  float crest = pow(max(s, 0.0), pk);
  float h = amp * (crest - mean);
  float th2 = TWO_PI * (c * 1.85 / W_LEN + t * W_SPEED * 1.35 / W_LEN) + 1.7 * wnoise(x * 0.13);   // shorter chop on top
  h += amp * 0.22 * (1.0 - 0.6 * shoal) * cos(th2);
  r.h = h; r.hc = amp * crest; r.ph = ph; r.shoal = shoal; r.s = s;
  return r;
}

// 0..1: how curled a wave is here. It rises as the water shallows, is full just before the break, and is gone once the wave has collapsed
float curlK(float dsm, float sh) {
  float up = 1.0 - smoothstep(BREAK_DEPTH + 0.5, BREAK_DEPTH + 1.4, dsm);
  float dn = smoothstep(BREAK_DEPTH - 0.35, BREAK_DEPTH + 0.05, dsm);
  return up * dn * smoothstep(0.5, 2.5, sh);
}

// direction the waves travel here (xz, toward the beach) and how fast the crest coordinate changes with position.
// g = direction away from the beach (handed in with each vertex)
vec3 waveDir(vec2 x, float sh, vec2 g) {
  float a = SHORE_HUG * 0.3;
  float b = SHORE_HUG;
  float u = clamp((sh - a) / (b - a), 0.0, 1.0);
  float w = 1.0 - u * u * (3.0 - 2.0 * u);
  float dw = -6.0 * u * (1.0 - u) / (b - a);
  float sw = -(SWELL.x * x.x + SWELL.y * x.y);
  vec2 gsw = -SWELL;
  vec2 gc = gsw + w * (g - gsw) + ((sh + SHORE_PHASE - sw) * dw) * g;
  float d = 0.5;
  float n0 = wnoise(x * 0.045);
  gc += 2.5 * vec2(wnoise((x + vec2(d, 0.0)) * 0.045) - n0, wnoise((x + vec2(0.0, d)) * 0.045) - n0) / d;
  float m = max(length(gc), 0.05);
  return vec3(-gc.x / m, -gc.y / m, m);
}

// the surface point of a wave, when its travel direction dm (xz direction and crest-spacing factor, from waveDir) and curl k are already known.
// It goes up and down with the waves, and is also pushed FORWARD in proportion to its height, so the top of a steep wave leans over the
// bottom and folds into a curling lip. Over the beach (depth < 0.02) it lies as a thin film on the sand.
vec3 surfPoint(vec2 x, float depth, float dsm, float sh, vec3 dm, float k, float t) {
  Wv w = waveAt(x, sh, dsm, t);
  float y = w.h * smoothstep(0.02, 0.30, depth);
  y = max(y, -0.75 * max(depth, 0.0));                                      // the surface never dips below the sea floor
  vec2 q = x;
  if (depth >= 0.02) {
    q = x + vec2(dm.x, dm.y) * min(CURL_B * k * w.hc / clamp(dm.z, 0.7, 3.0), 4.0);   // never more than 4 units, whatever the knobs
  } else {
    float lift = max(-depth, 0.0) + 0.012 + dot(x, x) / 80000.0;            // sits just above the sand; a bit higher far away (depth-buffer precision)
    float nearK = 1.0 - smoothstep(60.0, 110.0, length(x));
    y = mix(y, lift, nearK);
  }
  return vec3(q.x, y, q.y);
}

// vertex shader: where the water surface is
vec3 waterVertex(vec2 x, float depth, float dsm, float sh, vec2 g, float t) {
  float k = curlK(dsm, sh) * W_CURL;
  vec3 dm = vec3(0.0, 0.0, 1.0);
  if (k > 0.001) {
    dm = waveDir(x, sh, g);
  }
  return surfPoint(x, depth, dsm, sh, dm, k, t);
}

// fragment shader: returns the colour, with alpha < 0 meaning "no water here".
// p = where this point of the surface is now, x = where it started (before the waves pushed it), g = as in the vertex shader
vec4 shadeWater(vec3 p, vec2 x, float depth, float dsm, float sh, vec2 g, vec3 eye, float t) {
  if (depth < -1.05 * SWASH_MAX) return vec4(0.0, 0.0, 0.0, -1.0);
  float dist = length(eye - p);
  float nearK = 1.0 - smoothstep(60.0, 110.0, dist);
  Wv w0 = waveAt(x, sh, dsm, t);
  float al = SWELL.y * x.x - SWELL.x * x.y;                 // position along the crests
  float kc = curlK(dsm, sh) * W_CURL;                     // how curled the wave is here (can go above 1 when W_CURL > 1: leans more)
  float kcs = clamp(kc, 0.0, 1.0);                        // the same, limited to 0..1 for colour and foam

  // --- swash: how far up the beach the latest wave has run ---
  float fr = fract(w0.ph);                                   // 0 = crest is here, then grows behind it
  float rush = max(smoothstep(0.85, 1.0, fr), 1.0 - smoothstep(0.02, 0.75, fr));
  float vary = 0.55 + 0.45 * wnoise(vec2(floor(w0.ph) * 1.7, al * 0.30));
  float runup = SWASH_MAX * rush * vary * nearK;
  float wetLine = SWASH_MAX * 0.5 * (0.7 + 0.3 * wnoise(vec2(al * 0.4, 3.0))) * nearK;
  float tau = depth + runup;                                 // > 0: water over this spot
  if (depth + max(runup, wetLine) < 0.0) return vec4(0.0, 0.0, 0.0, -1.0);

  // --- surface normal, plus ripples. Where a wave is curling, it is the normal of the leaning surface itself (so the lip and the inside of
  // the barrel are lit properly); everywhere else the cheap slope of the wave height is enough ---
  float e = 0.12;
  vec3 Ngeo = vec3(0.0, 1.0, 0.0);
  float under = 0.0;                                         // 1 on the underside of a curling lip (the inside of the barrel)
  if (kc > 0.001) {
    vec3 dm = waveDir(x, sh, g);
    vec3 R0 = surfPoint(x, depth, dsm, sh, dm, kc, t);
    vec3 Rx = surfPoint(x + vec2(e, 0.0), depth, dsm, sh, dm, kc, t);
    vec3 Rz = surfPoint(x + vec2(0.0, e), depth, dsm, sh, dm, kc, t);
    vec3 Nc = cross(Rz - R0, Rx - R0);
    float nl = length(Nc);
    if (nl > 0.000000001) {
      Ngeo = Nc / nl;
    }
    under = 1.0 - smoothstep(-0.10, 0.10, Ngeo.y);
  } else {
    Wv wa = waveAt(x + vec2(e, 0.0), sh, dsm, t);
    Wv wb = waveAt(x + vec2(0.0, e), sh, dsm, t);
    Ngeo = normalize(vec3((w0.h - wa.h) / e, 1.0, (w0.h - wb.h) / e));
  }
  float slopeK = 1.0 / (1.0 + dist * 0.022);
  vec3 N = normalize(vec3(Ngeo.x * slopeK, Ngeo.y, Ngeo.z * slopeK));
  float fade1 = 1.0 - smoothstep(40.0, 160.0, dist);
  float fade2 = 1.0 - smoothstep(10.0, 70.0, dist);
  vec2 rg = wgrad(x * 1.6 + vec2(t * 0.30, t * 0.50)) * (0.06 * fade1) + wgrad(x * 4.3 - vec2(t * 0.45, -t * 0.35)) * (0.035 * fade2);
  vec2 rf = wgrad(x * 0.35 + vec2(t * 0.10, t * 0.22)) * 0.07;   // broad undulation that survives far away (for the sparkle)
  vec3 Nb = normalize(N + vec3(-rg.x, 0.0, -rg.y));
  vec3 Ng = normalize(N + vec3(-(rg.x + rf.x) * 0.85, 0.0, -(rg.y + rf.y) * 0.85));
  vec3 V = normalize(eye - p);
  if (dot(Nb, V) < 0.0) {
    Nb = -Nb;
    Ng = -Ng;
  }
  float NV = max(dot(Nb, V), 0.0);
  float F = (0.02 + 0.98 * pow(1.0 - NV, 5.0)) * (1.0 - 0.8 * under);
  vec3 R = reflect(-V, Nb);
  vec3 sky = mix(SKY_LOW, SKY_HIGH, smoothstep(0.0, 0.7, R.y));

  // --- colour of the water itself ---
  vec3 body = mix(SHALLOW_C, LAGOON_C, smoothstep(0.05, 0.8, depth));
  body = mix(body, DEEP_C, smoothstep(1.0, 3.0, depth));
  float lift = clamp(w0.h / 0.16, -1.0, 1.0);
  body = mix(body, body * vec3(0.78, 0.88, 0.95), clamp(-lift, 0.0, 1.0) * 0.6);           // troughs go a little darker
  body += vec3(0.04, 0.24, 0.19) * (smoothstep(0.35, 1.0, lift) * (0.4 + 0.6 * w0.shoal));  // only the top of the crest glows turquoise
  body = mix(body, HAZE_C, smoothstep(70.0, 320.0, dist));
  float tilt = (Ngeo.x * (eye.x - p.x) + Ngeo.z * (eye.z - p.z)) / max(length(vec2(eye.x - p.x, eye.z - p.z)), 0.001);   // how much the wave leans toward the viewer
  float faceK = smoothstep(0.02, 0.10, tilt) * (0.30 + 0.70 * w0.shoal) * (1.0 - smoothstep(90.0, 300.0, dist));
  body = mix(body, vec3(0.24, 0.42, 0.34), faceK * 0.80);                                    // the front of a wave is dark green
  float lipK = smoothstep(0.55, 0.92, w0.s) * kcs * (1.0 - under);                            // the top of a curling wave
  body = mix(body, vec3(0.40, 0.76, 0.60), lipK * 0.60);                                     // the sky shows through the thin lip: bright green
  body = mix(body, vec3(0.16, 0.50, 0.44), under * 0.90);                                    // inside the barrel: deep green
  vec3 Rg = reflect(-V, Ng);
  float glint = pow(max(dot(Rg, SUN), 0.0), 900.0) * GLITTER;
  float sheen = pow(max(dot(R, SUN), 0.0), 24.0) * 0.22 * GLITTER;
  vec3 col = mix(body, sky, F * 0.80) + vec3(1.0, 0.97, 0.90) * (glint * 2.2 + sheen);
  col += vec3(0.10, 0.30, 0.22) * (under * kcs);                                              // sun shining through the tube

  float shallowK = 1.0 - smoothstep(0.2, 1.3, depth);
  float cau = wcaustic(x * 1.25, t) * shallowK;
  col += vec3(1.0, 0.97, 0.86) * (cau * 0.20);

  // --- white water: breaking waves between the surf line and the beach, plus a few caps out at sea ---
  float band = smoothstep(BREAK_DEPTH - 0.55, BREAK_DEPTH - 0.20, dsm) * (1.0 - smoothstep(BREAK_DEPTH + 0.15, BREAK_DEPTH + 0.55, dsm));
  float resid = 0.22 * smoothstep(0.3, 1.5, sh) * (1.0 - smoothstep(1.5, 6.0, sh));
  float seg = 0.45 + 0.55 * smoothstep(0.22, 0.62, wnoise(vec2(al * 0.10, floor(w0.ph) * 3.7)));   // some stretches of a crest break hard, others barely
  float strength = max(band * seg * 1.05, resid * (0.5 + 0.5 * seg) * (1.0 - smoothstep(80.0, 220.0, dist))) * FOAM_AMT;
  float crestT = smoothstep(0.62, 0.92, w0.s);
  float trailT = (1.0 - smoothstep(0.02, 0.95, fr)) * 0.95;                                   // foam left behind the crest
  float cap = smoothstep(0.82, 0.98, w0.s) * smoothstep(0.66, 0.82, wnoise(x * 0.5 + vec2(t * 0.1, 0.0))) * 0.55 * smoothstep(BREAK_DEPTH + 1.0, BREAK_DEPTH + 2.5, dsm);
  float fm = clamp(strength * max(crestT, trailT) + cap * FOAM_AMT, 0.0, 1.0);
  float lace = wfbm(vec2(waveCoord(x, sh) * 0.9, al * 0.38) * 1.5 + vec2(t * 0.3, 0.0)) * 0.78 + wnoise(x * 5.5 + vec2(t * 0.7, -t * 0.5)) * 0.22;
  float foam = smoothstep(0.70 - 0.40 * fm, 0.84 - 0.40 * fm, lace) * smoothstep(0.0, 0.08, fm);
  // the lip of a curling wave: a broken white edge along the top, and thin froth on the barrel's inside
  float lipF = smoothstep(0.80, 0.95, w0.s) * kcs * smoothstep(0.30, 0.55, wnoise(x * vec2(1.6, 2.6) + vec2(t * 0.5, 0.0)) * 0.6 + wnoise(x * 6.0 + vec2(t, 0.0)) * 0.4);
  foam = max(foam, lipF * 0.90);
  foam = max(foam, under * kcs * 0.25 * smoothstep(0.50, 0.70, wnoise(x * 4.0 + vec2(0.0, t * 0.8))));

  // --- swash foam: the leading edge and the froth behind it as a wave runs up the sand ---
  float lead = (1.0 - smoothstep(0.0, 0.045, tau)) * step(0.0, tau);
  float bore = (1.0 - smoothstep(0.03, 0.18, tau)) * 0.55 * step(0.0, tau);
  float lace2 = wfbm(x * 2.6 + vec2(t * 0.25, 0.0)) * 0.70 + wnoise(x * 7.0 - vec2(t * 0.6, 0.0)) * 0.30;
  float sf = clamp(lead + bore, 0.0, 1.0) * smoothstep(0.34, 0.56, lace2) * nearK * FOAM_AMT;
  foam = max(foam, sf);
  foam = clamp(foam, 0.0, 1.0);

  // --- transparency ---
  float alpha = smoothstep(0.0, 2.2, depth) * 0.9 + F * 0.65 + glint + sheen * 0.5 + cau * 0.10;
  alpha += clamp(lift, 0.0, 1.0) * 0.12 * w0.shoal;
  alpha += under * 0.30;
  alpha = clamp(alpha, 0.10, 0.96);

  // --- over the beach: a thin film where the wave has reached, damp darker sand just beyond it ---
  float above = 1.0 - smoothstep(-0.02, 0.03, depth);
  float filmW = smoothstep(0.0, 0.03, tau);
  col = mix(col, mix(WET_SAND, col, filmW), above);
  alpha = mix(alpha, mix(0.45, alpha, filmW), above);

  col = mix(col, mix(FOAM_C * (0.90 + 0.10 * Nb.y), body + vec3(0.30), 0.25), foam);   // foam is white, a little tinted by the water under it
  alpha = max(alpha, foam * 0.88);
  alpha = max(alpha, smoothstep(30.0, 90.0, dist));
  return vec4(col, alpha);
}
)";

static const char *WATER_VS_MAIN = R"(
in vec3 vertexPosition; in vec2 vertexTexCoord; in vec4 vertexColor; uniform mat4 mvp; uniform float t;
out vec3 p; out vec2 x0; out float depth; out float dsm; out float sh; out vec2 gd;
void main(){
  float d0 = vertexTexCoord.x;
  float s0 = vertexTexCoord.y;
  float m0 = vertexColor.b * 2.55;
  vec2 g0 = vertexColor.rg * 2.0 - 1.0;
  vec2 xz = vec2(vertexPosition.x, vertexPosition.z);
  vec3 q = waterVertex(xz, d0, m0, s0, g0, t);
  depth = d0; sh = s0; dsm = m0; gd = g0; x0 = xz; p = q;
  gl_Position = mvp*vec4(q, 1.0);
})";

static const char *WATER_FS_MAIN = R"(
in vec3 p; in vec2 x0; in float depth; in float dsm; in float sh; in vec2 gd; out vec4 o; uniform float t; uniform vec3 eye;
void main(){
  vec4 c = shadeWater(p, x0, depth, dsm, sh, gd, eye, t);
  if (c.w < 0.0) discard;
  o = c;
})";

static const std::string WATER_VS_SRC = std::string("#version 330\n") + WATER_COMMON + WATER_VS_MAIN;
static const std::string WATER_FS_SRC = std::string("#version 330\n") + WATER_COMMON + WATER_FS_MAIN;
static const char *VS = WATER_VS_SRC.c_str();   // main() already does LoadShaderFromMemory(VS, FS): nothing to change there
static const char *FS = WATER_FS_SRC.c_str();
// =================== end WATER ===================


static void Trilobite(Builder &b, float u, float v, float len, float yaw) {
    Vector2 g = W(u, v, -.2f);
    Vector3 o = { g.x, Ground(g.x,g.y,0) + .07f, g.y };
    auto At = [&](float x, float y, float z) { return Vector3Add(o, Vector3RotateByAxisAngle({x*len,y*len,z*len}, {0,1,0}, yaw)); };
    auto Part = [&](float x, float y, float z, float rx, float ry, float rz, Color k, int N = 20, int M = 12) {
        b.Blob(At(x,y,z), {rx*len,ry*len,rz*len}, k, 0, yaw, N, M); };
    Color shell = {135,114,78,255}, dark = {82,66,44,255};
    Part(0,0,-.3f, .34f,.12f,.2f, shell);
    Part(0,.07f,-.31f, .12f,.1f,.15f, shell);
    for (int i = 0; i < 10; i++) {
        float k = 1 - i*i*.004f, z = -.14f + i*.055f;
        Part(0,0,z, .31f*k,.07f,.032f, i%2 ? shell : dark, 16, 8);
        Part(0,.05f,z, .11f*k,.07f,.03f, i%2 ? dark : shell, 12, 6);
    }
    Part(0,0,.43f, .17f,.06f,.12f, shell);
    for (int s = -1; s <= 1; s += 2) {
        Part(s*.15f,.1f,-.33f, .04f,.04f,.06f, dark, 10, 6);
        for (int i = 0; i < 14; i++) Part(s*(.08f + i*.026f), .03f, -.48f - i*.021f, .012f,.012f,.018f, dark, 6, 4);
    }
}

static void SandHill(Builder &b) {
    for (int i = 0; i < 2600; i++) {                                    // small pebbles
        Vector2 g = W(Lerp(HILL_U0, HILL_U1, powf(Hash(i, 701), 1.3f)), Lerp(205, 290, Hash(i, 702)));
        Color c; float h = HillHeight(g.x, g.y, &c);
        if (h <= .06f) continue;
        float s = .12f + .3f*powf(Hash(i, 703), 2.0f);
        Color k = Mix(Color{150,135,115,255}, Color{185,165,140,255}, Hash(i, 704));
        if (Hash(i, 705) < .12f) k = Color{150,112,92,255};
        if (Hash(i, 706) < .08f) k = Color{98,92,85,255};
        b.Blob({g.x, Ground(g.x, g.y, 0) + s*.25f, g.y}, {s*1.3f, s*.6f, s}, k, .5f, Hash(i, 707)*6, 5, 3);
    }
    for (int i = 0; i < 18; i++) {                                      // bigger flat slabs
        Vector2 g = W(Lerp(HILL_U0, HILL_U1 - 60, Hash(i, 711)), Lerp(210, 270, Hash(i, 712)));
        if (HillHeight(g.x, g.y, 0) <= .12f) continue;
        float s = .4f + .8f*powf(Hash(i, 713), 2.0f);
        Color k = Mix(Color{176,140,105,255}, Color{160,110,82,255}, Hash(i, 714));
        if (Hash(i, 715) < .2f) k = Color{120,108,92,255};
        b.Blob({g.x, Ground(g.x, g.y, 0) + s*.2f, g.y}, {s*1.5f, s*.55f, s}, k, .8f, Hash(i, 716)*6, 10, 7);
    }
    // the photo's boulders at the toe of the bank: tan slab, big dark boulder, mossy rock
    Vector2 g = W(90, 272);  b.Blob({g.x, Ground(g.x, g.y, 0) + .3f, g.y}, {1.6f, .7f, 1.2f}, Color{170,112,85,255}, .6f, .3f, 12, 8);
    g = W(175, 266);         b.Blob({g.x, Ground(g.x, g.y, 0) + .45f, g.y}, {1.6f, 1.1f, 1.3f}, Color{62,58,54,255}, .7f, 1.1f, 14, 9);
    g = W(20, 262);          b.Blob({g.x, Ground(g.x, g.y, 0) + .35f, g.y}, {1.1f, .8f, .9f}, Color{125,118,80,255}, .6f, 2.0f, 12, 8);
}

static const float PLAT_SHIFT_X = -4.5f;   // + = move right, - = move left
static const float PLAT_SHIFT_Z = -13.5f;  // - = move further away from you, + = closer
static const float PLAT_TURN    = 0.0f;    // radians; + swings the far tip to the left, - to the right

// ---- v6 ---- PASTE THIS over everything from the line "// Outline traced from your drawing" down to the line
// "// =================== end FORESHORE ROCK SHELF" (both included). Your PLAT_SHIFT_X / PLAT_SHIFT_Z / PLAT_TURN lines
// stay where they are, ABOVE this. They are deliberately not repeated here, so your placement can't be overwritten.
//
// v6: much less sand, and a flaky look: the rock breaks into thin tilted plates (real height), each with its own tint
// and a dark joint around it, plus finer flakes in the colour, and a chipped plate-by-plate rim.
static const float PLAT_SAND  = 1.0f;  // how much sand lies on the rock: 0 = none, 1 = default, 2 = a lot
static const float PLAT_FLAKE = 1.0f;  // how flaky: 0 = smooth, 1 = default, 1.6 = very flaky

// Outline traced from your drawing, in PHOTO PIXELS (u across, v down). Converted to world units in PlatInit().
static const float PLAT_OUT[][2] = {
    {762,301}, {748,299}, {737,290}, {714,281}, {704,281}, {697,286},
    {672,293}, {616,293}, {595,288}, {559,287}, {541,297}, {523,298},
    {500,305}, {480,302}, {452,309}, {385,314}, {367,320}, {349,320},
    {298,330}, {245,330}, {231,327}, {207,333}, {155,333}, {145,329},
    {119,330}, {94,324}, {78,325}, {68,319}, {14,326}, {-60,327},
    {-170,332}, {-270,342}, {-350,368}, {-400,430}, {-415,530}, {-405,640},
    {-375,735}, {-305,795}, {-210,828}, {-90,836}, {30,824}, {140,800},
    {235,772}, {300,750}, {322,742}, {347,732}, {364,717}, {378,715},
    {404,704}, {455,665}, {480,652}, {508,644}, {535,629}, {546,618},
    {568,613}, {593,597}, {631,594}, {645,584}, {656,570}, {726,529},
    {754,524}, {775,507}, {817,486}, {820,478}, {815,457}, {795,446},
    {772,440}, {730,434}, {698,435}, {662,425}, {584,429}, {577,425},
    {580,414}, {630,379}, {651,382}, {686,367}, {738,361}, {753,348},
    {776,340}, {778,332} };
static const float PLAT_HOLE[][2] = { // the sandy lagoon: NOT rock
    {203,440}, {237,464}, {301,467}, {316,461}, {323,451}, {422,456},
    {462,446}, {467,440}, {504,445}, {535,445}, {548,440}, {554,434},
    {554,430}, {546,423}, {529,417}, {496,414}, {472,415}, {459,406},
    {447,405}, {389,389}, {348,391}, {314,386}, {293,386}, {281,394},
    {269,397}, {262,403}, {229,414}, {208,429} };
static Poly platOut, platHole;
static const float PLAT_CX = -2.5f, PLAT_CZ = -23.0f;  // centre of the shelf in its own (photo-traced) layout
static const float PLAT_RX = 11.5f, PLAT_RZ = 16.5f;   // the bank at the far left is trimmed off with this ellipse

// raised blocks on the shelf. u, v = where its TOP shows in the photo, ru, rv = radii in photo pixels,
// ang = turn, h = height above the shelf (world units), p = squareness (2 = oval, 4 = squarish)
struct PBump { float u, v, ru, rv, ang, h, p; };
static PBump platBump[3];
static const int PLAT_NB = 48;
static float platBed[PLAT_NB]; // heights of the bedding planes: every ledge sits on one of these
// slabs that jut out from the edge: x, z, half-length, half-width, turn (in the shelf's own layout)
static const int PLAT_NJ = 26;
static float platJ[PLAT_NJ][5];

static void PlatInit() {
    platOut.clear(); platHole.clear();
    for (auto &p : PLAT_OUT) platOut.push_back(W(p[0], p[1], .25f));
    for (auto &p : PLAT_HOLE) platHole.push_back(W(p[0], p[1], .25f));
    platBed[0] = 0;
    for (int i = 0; i + 1 < PLAT_NB; i++) platBed[i+1] = platBed[i] + .10f*(.45f + 1.3f*Hash(i, 931));
    platBump[0] = { 362, 548, 80, 32, -.10f, .22f, 3.4f };  // squarish red-brown boulder
    platBump[1] = { 404, 488, 84, 28,  .06f, .26f, 2.8f };  // dark porous rock behind it
    platBump[2] = { 520, 556, 92, 48,  .30f, .07f, 2.8f };  // low grey shelf with the limpets
    // jut-outs: slabs poking out of the outline here and there, long side along the edge
    int n = (int)platOut.size();
    for (int i = 0; i < PLAT_NJ; i++) {
        int k = (int)((i + .6f*Hash(i, 951))*n/PLAT_NJ) % n;
        Vector2 a = platOut[k], b = platOut[(k + 1) % n];
        float tx = b.x - a.x, tz = b.y - a.y, tl = sqrtf(tx*tx + tz*tz) + 1e-4f; tx /= tl; tz /= tl;
        float ox = a.x - PLAT_CX, oz = a.y - PLAT_CZ, ol = sqrtf(ox*ox + oz*oz) + 1e-4f; ox /= ol; oz /= ol; // outward
        float hl = .8f + 1.7f*Hash(i, 952), hw = .35f + .55f*Hash(i, 953);
        float out = .35f + .5f*Hash(i, 954);
        platJ[i][0] = a.x + ox*out; platJ[i][1] = a.y + oz*out; platJ[i][2] = hl; platJ[i][3] = hw;
        platJ[i][4] = atan2f(tz, tx) + (Hash(i, 955) - .5f)*.7f;
    }
}

// world <-> the shelf's own layout
static Vector2 PlatToLocal(float x, float z) {
    float dx = x - PLAT_CX - PLAT_SHIFT_X, dz = z - PLAT_CZ - PLAT_SHIFT_Z, c = cosf(PLAT_TURN), s = sinf(PLAT_TURN);
    return { PLAT_CX + dx*c + dz*s, PLAT_CZ - dx*s + dz*c };
}
static Vector2 PlatToWorld(float lx, float lz) {
    float dx = lx - PLAT_CX, dz = lz - PLAT_CZ, c = cosf(PLAT_TURN), s = sinf(PLAT_TURN);
    return { PLAT_CX + PLAT_SHIFT_X + dx*c - dz*s, PLAT_CZ + PLAT_SHIFT_Z + dx*s + dz*c };
}
// the photo pixel that a layout point corresponds to (so colours and blocks sit where the photo has them)
static Vector2 PlatPhoto(float lx, float lz) { float d = fmaxf(-lz, 1.0f); return { 672 + lx*811/d, 180 + 4.75f*811/d }; }

// signed distance in world units to the shelf's edge: positive on the rock, negative off it (the lagoon counts as off)
static float PlatSd(float lx, float lz) {
    Vector2 q = { lx + (Fbm(lx*.15f, lz*.15f) - .5f)*1.3f + (Noise(lx*.55f + 4, lz*.55f) - .5f)*.5f,
                  lz + (Fbm(lx*.15f + 9, lz*.15f) - .5f)*1.3f + (Noise(lx*.55f, lz*.55f + 8) - .5f)*.5f }; // ragged edge
    float s = Sdf(platOut, q);
    for (int i = 0; i < PLAT_NJ; i++) { // slabs that stick out of the edge
        float dx = q.x - platJ[i][0], dz = q.y - platJ[i][1], c = cosf(platJ[i][4]), sn = sinf(platJ[i][4]);
        float a = fabsf(dx*c + dz*sn) - platJ[i][2], b = fabsf(-dx*sn + dz*c) - platJ[i][3];
        s = fmaxf(s, -fmaxf(a, b));
    }
    s = fminf(s, -Sdf(platHole, q));
    float ex = (q.x - PLAT_CX)/PLAT_RX, ez = (q.y - PLAT_CZ)/PLAT_RZ;
    return fminf(s, (1 - sqrtf(ex*ex + ez*ez))*fminf(PLAT_RX, PLAT_RZ)*.6f);
}

// which bedding plane a height is in
static int PlatBedIdx(float L) {
    if (L <= 0) return 0;
    int k = 0;
    while (k < PLAT_NB - 2 && platBed[k + 1] <= L) k++;
    return k;
}
// snap a height to the bedding planes: wide gently tilted treads, then a short steep riser up to the next bed
static float PlatQuant(float L) {
    if (L <= 0) return L;
    int k = PlatBedIdx(L);
    float t = (L - platBed[k])/(platBed[k + 1] - platBed[k]);
    return platBed[k] + (platBed[k + 1] - platBed[k])*(.35f*t + .65f*Smooth(.78f, 1.0f, t));
}

// nearest-point cells (straight-edged, angular): distance to the joint between cells + a cell id
static void PlatCells(float x, float z, float size, int seed, float *edge, int *id) {
    float px = x/size, pz = z/size; int ix = (int)floorf(px), iz = (int)floorf(pz);
    float d1 = 1e9f, d2 = 1e9f; int best = 0;
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        int cx = ix + a, cz = iz + b;
        float fx = cx + .15f + .7f*Hash(cx*7 + seed, cz*13 + 1), fz = cz + .15f + .7f*Hash(cx*5 + 3, cz*11 + seed);
        float d = (fx - px)*(fx - px) + (fz - pz)*(fz - pz);
        if (d < d1) { d2 = d1; d1 = d; best = (int)((unsigned)cx*73856093u ^ (unsigned)cz*19349663u ^ (unsigned)seed); }
        else if (d < d2) d2 = d;
    }
    *edge = (sqrtf(d2) - sqrtf(d1))*size; *id = best;
}

// 0..1 shape of a raised block (flat top, steep sides), measured on the photo pixels so it sits where you see it
static float PlatBumpShape(const PBump &b, float u, float v) {
    float vc = b.v + (b.v - 180)*b.h/4.5f;
    float dx = u - b.u, dy = v - vc, c = cosf(b.ang), s = sinf(b.ang);
    float lx = (dx*c + dy*s)/b.ru, ly = (-dx*s + dy*c)/b.rv;
    float r = powf(powf(fabsf(lx), b.p) + powf(fabsf(ly), b.p), 1.0f/b.p);
    r *= 1 + (Fbm(u*.05f + b.u, v*.07f) - .5f)*.4f;
    return 1 - Smooth(.62f, 1.0f, r);
}

// flaky plates: nearest-point cells in PLATE units. Returns the nearest plate's id, the distance to the joint with its
// neighbour (plate units) and the offset from the plate's own centre.
static void PlatPlates(float px, float pz, int seed, float *edge, int *id, float *ox, float *oz) {
    int ix = (int)floorf(px), iz = (int)floorf(pz);
    float d1 = 1e9f, d2 = 1e9f, bx = 0, bz = 0; int best = 0;
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        int cx = ix + a, cz = iz + b;
        float fx = cx + .12f + .76f*Hash(cx*7 + seed, cz*13 + 1), fz = cz + .12f + .76f*Hash(cx*5 + 3, cz*11 + seed);
        float d = (fx - px)*(fx - px) + (fz - pz)*(fz - pz);
        if (d < d1) { d2 = d1; d1 = d; best = (int)((unsigned)cx*73856093u ^ (unsigned)cz*19349663u ^ (unsigned)seed); bx = px - fx; bz = pz - fz; }
        else if (d < d2) d2 = d;
    }
    *edge = sqrtf(d2) - sqrtf(d1); *id = best; *ox = bx; *oz = bz;
}

struct PlatV { Vector3 p; float sd, crack, crack2, pool, w[3], lx, lz, u, v, G, land, fh, fe, fe2, ft, ft2; int bed; }; // one point of the shelf

static PlatV PlatEval(float x, float z) {
    PlatV r;
    Vector2 L0 = PlatToLocal(x, z); float lx = L0.x, lz = L0.y;
    Vector2 uv = PlatPhoto(lx, lz); float u = uv.x, v = uv.y;
    float l = PlatSd(lx, lz);                                  // world units, > 0 on the rock
    // plates: big ones are real geometry (wider than deep), small flakes only change the colour
    float fe, fox, foz, fe2, fox2, foz2; int fid, fid2;
    PlatPlates(lx/.9f, lz/.5f, 41, &fe, &fid, &fox, &foz);
    PlatPlates(lx/.34f, lz/.2f, 57, &fe2, &fid2, &fox2, &foz2);
    l += (Hash(fid, 75) - .5f)*.32f*fminf(PLAT_FLAKE, 2.0f)*(1 - Smooth(0, 1.0f, fabsf(l))); // the rim is chipped plate by plate
    float G = Ground(x, z, 0), base = fmaxf(G, .02f);          // a hair above the water, so the rim can't flicker
    float land = Smooth(-.06f, .22f, G);                       // 1 where the ground under the rock is dry sand
    float amp = .4f + .6f*Smooth(0, 3, l);                     // flatter near the rim
    float E = .20f + .03f*Smooth(0, 5, l);                     // a low flat shelf, a little above the water
    float Lh = E + (Fbm(lx*.07f + 3, lz*.07f) - .5f)*.12f*amp + (Fbm(lx*.5f, lz*.5f + 5) - .5f)*.015f;
    Lh += (lx - PLAT_CX)*.004f - (lz - PLAT_CZ)*.003f;         // beds dip very gently, so ledges follow contours
    float e1, e2; int id1, id2;
    PlatCells(lx, lz, 3.0f, 11, &e1, &id1); PlatCells(lx, lz, 7.0f, 29, &e2, &id2);
    Lh += ((Hash(id1, 2) - .5f)*.07f + (Hash(id2, 3) - .5f)*.09f)*amp;
    // shallow pools on the flat tongue (photo pixels): centre u, v, radii
    static const float pl[][4] = { {528, 321, 64, 9}, {531, 348, 20, 5}, {430, 343, 26, 5}, {641, 348, 24, 5} };
    float pool = 0;
    for (auto &q : pl) {
        float rr = sqrtf((u - q[0])*(u - q[0])/(q[2]*q[2]) + (v - q[1])*(v - q[1])/(q[3]*q[3])) + (Fbm(u*.08f, v*.2f) - .5f)*.5f;
        pool = fmaxf(pool, 1 - Smooth(.6f, 1.0f, rr));
    }
    Lh -= .12f*pool;
    r.bed = PlatBedIdx(Lh);
    float h = PlatQuant(Lh) + (Noise(lx*2.5f, lz*2.5f) - .5f)*.012f;
    r.crack = (1 - Smooth(0, .11f, e1))*(Hash(id1, 5) > .45f ? 1.0f : 0.0f);
    r.crack2 = (1 - Smooth(0, .16f, e2))*(Hash(id2, 6) > .35f ? 1.0f : 0.0f);
    for (int i = 0; i < 3; i++) { r.w[i] = PlatBumpShape(platBump[i], u, v); h += platBump[i].h*r.w[i]; }
    // the edge: over water it steps down in a few ledges; over sand it just disappears under the sand
    float le = l + (Noise(lx*.9f + 2, lz*.9f) - .5f)*.5f;
    float s3 = Clamp(le/1.3f, 0, 1)*3, fl = floorf(s3);
    float stepped = (fl + Smooth(.55f, 1.0f, s3 - fl))/3.0f;
    float ramp = Lerp(stepped, Smooth(0, .7f, l), land);      // over dry sand the rock has a short, visible lip
    float top = fmaxf(base + h*ramp, G + .03f);                // never under the sand
    float y = Lerp(G - .25f, top, Smooth(-.16f, .06f, l));     // hidden under the sand / sea floor outside the rock
    // plate heights: added AFTER the mesh is smoothed, so the plate edges stay sharp. None in the pools, on the blocks
    // or outside the rock.
    float fa = Hash(fid, 72)*2*PI;
    float patchy = .35f + .65f*Smooth(.30f, .58f, Fbm(lx*.12f + 50, lz*.12f));               // some stretches are smoother
    float fh = ((Hash(fid, 71) - .5f)*.085f + (fox*cosf(fa) + foz*sinf(fa))*.04f)*patchy*fminf(PLAT_FLAKE, 2.0f);
    fh *= Smooth(0, .3f, l)*(1 - Smooth(.1f, .5f, pool))*(1 - .6f*fmaxf(r.w[0], fmaxf(r.w[1], r.w[2])));
    r.p = Vector3{ x, y, z }; r.sd = l; r.pool = pool; r.lx = lx; r.lz = lz; r.u = u; r.v = v; r.G = G; r.land = land;
    r.fh = fh; r.fe = fe; r.fe2 = fe2; r.ft = Hash(fid, 73); r.ft2 = Hash(fid2, 74);
    return r;
}

static Color PlatColor(const PlatV &q, Vector3 n, float ao) {
    float x = q.lx, z = q.lz, y = q.p.y, u = q.u, v = q.v;
    float t1 = Fbm(x*.55f, z*.55f), t2 = Fbm(x*.9f + 7, z*.9f), t3 = Fbm(x*.25f + 40, z*.25f);
    // rust <-> terracotta, gently darker bands, pale grey lichen patches
    Color c = Mix(Color{122,78,60,255}, Color{156,98,74,255}, Smooth(.35f, .65f, t1));
    c = Mix(c, Color{96,62,50,255}, .55f*Smooth(.46f, .70f, t2));
    float pale = Smooth(.48f, .64f, t3)*(.4f + .6f*Smooth(.4f, .7f, Fbm(x*1.2f, z*1.2f + 3)));
    c = Mix(c, Color{186,172,152,255}, .55f*pale);
    // every bed has its own tint, so the ledges read as separate layers (warmer, greyer, darker)
    float bt = Hash(q.bed, 61), bw = Hash(q.bed, 62);
    c = Mul(c, .86f + .28f*bt);
    c = Mix(c, Color{140,120,100,255}, .22f*bw);
    // flaky plates: every plate has its own tint, a dark joint around it, a lighter chipped rim; small flakes on top
    float fk = Clamp(PLAT_FLAKE, 0.0f, 2.0f)*(.35f + .65f*Smooth(.30f, .58f, Fbm(x*.12f + 50, z*.12f)));
    c = Mul(c, 1 + (.86f + .28f*q.ft - 1)*fk);
    c = Mix(c, Color{150,128,110,255}, .20f*Smooth(.62f, .85f, q.ft2)*fk);            // pale grey-tan flakes
    c = Mix(c, Color{104,60,46,255}, .20f*Smooth(.70f, .90f, q.ft)*fk);              // dark rusty plates
    float joint = 1 - Smooth(0, .09f, q.fe), joint2 = (1 - Smooth(0, .10f, q.fe2))*(q.ft2 > .35f ? 1.0f : 0.0f);
    c = Mul(c, 1 - .50f*joint*fk - .28f*joint2*fk);
    c = Mul(c, 1 + .16f*Smooth(.09f, .18f, q.fe)*(1 - Smooth(.18f, .34f, q.fe))*fk); // lighter chipped rim
    // the flat tongue is a paler tan-grey shelf with darker weathered edges
    float tg = (1 - Smooth(372, 420, v))*Smooth(120, 260, u);
    Color tc = Mix(Color{176,152,124,255}, Color{130,116,102,255}, Smooth(.35f, .65f, t2));
    tc = Mix(tc, Color{80,68,60,255}, .6f*(1 - Smooth(0, 1.2f, q.sd)));
    c = Mix(c, tc, tg);
    // steep faces are shaded dark, olive-brown toward the back like the photo
    float slope = 1 - n.y, riser = Smooth(.22f, .55f, slope);
    Color rc = Mix(Color{86,64,52,255}, Color{88,86,58,255}, Clamp(.5f*Smooth(420, 330, v) + .25f*t2, 0, 1));
    c = Mix(c, rc, .85f*riser);
    // a lighter lip where a tread meets its riser
    c = Mul(c, 1 + .16f*Smooth(.08f, .2f, slope)*(1 - Smooth(.2f, .32f, slope)));
    // the wet slab at the near edge: olive green + red-brown stains
    float wet = Smooth(600, 660, v)*Smooth(40, 140, u)*(1 - Smooth(420, 520, u));
    Color wc = Mix(Color{96,100,62,255}, Color{138,72,54,255}, Smooth(.45f, .65f, Fbm(x*1.1f + 15, z*1.1f)));
    c = Mix(c, wc, .8f*wet);
    // the three blocks
    float g = Fbm(x*3.1f, z*3.1f);
    Color red = Mix(Color{116,68,54,255}, Color{150,92,72,255}, Smooth(.3f, .7f, t1));
    red = Mix(red, Color{170,148,134,255}, .28f*Smooth(.58f, .72f, Fbm(x*2.0f, z*2.0f + 9)));
    Color dk = Mix(Color{46,44,44,255}, Color{100,95,88,255}, Smooth(.4f, .8f, g));
    dk = Mul(dk, 1 - .30f*Smooth(.62f, .8f, Noise(x*9, z*9)));
    Color gr = Mix(Color{78,74,66,255}, Color{112,104,88,255}, Smooth(.3f, .7f, g));
    c = Mix(c, red, Smooth(.25f, .6f, q.w[0]));
    c = Mix(c, dk, Smooth(.25f, .6f, q.w[1]));
    c = Mix(c, gr, Smooth(.25f, .6f, q.w[2]));
    c = Mix(c, Color{70,78,66,255}, .70f*Smooth(.2f, .7f, q.pool));    // shallow pools: dark wet rock
    // joints: thin dark cracks and wider ones, rust-stained
    float cr = fmaxf(q.crack*.8f, q.crack2);
    c = Mul(c, 1 - .42f*cr);
    c = Mix(c, Color{110,64,46,255}, .25f*cr*Smooth(.45f, .7f, Fbm(x*1.4f, z*1.4f + 6)));
    c = Mix(c, Color{84,92,56,255}, .30f*(1 - Smooth(.10f, .40f, y))); // greenish and wet at the waterline
    c = Mul(c, .66f + .34f*Smooth(.10f, .55f, y));
    c = Mul(c, .90f + .20f*Fbm(x*6.0f, z*6.0f));       // grain
    c = Mul(c, .93f + .14f*Noise(x*16.0f, z*16.0f));   // fine speckle
    // SAND lying on the rock: thickest along the landward side, collects in hollows and cracks, in wind-blown patches
    float dry = Smooth(-.12f, .30f, q.G);                                      // how much dry beach is under/next to this spot
    float edgeS = (1 - Smooth(.05f, 1.0f, q.sd))*dry;                          // only a thin fringe along the landward rim
    float hollow = Smooth(.40f, .72f, 1 - ao)*(.10f + .40f*dry);               // a little in deep crevices
    float drift = Smooth(.74f, .85f, Fbm(x*.5f + 21, z*.5f + 3))*(.05f + .45f*dry); // a few wind-blown patches
    float streak = Smooth(.68f, .90f, Noise(x*.35f + 8, z*2.4f))*dry*.22f;    // thin drifts lying across the shelf
    float sand = Clamp(edgeS*(.45f + .55f*Fbm(x*1.3f, z*1.3f)) + hollow + drift + streak + .16f*cr*dry, 0, 1)*PLAT_SAND;
    sand = Smooth(.28f, .58f, sand + (Fbm(x*2.6f + 5, z*2.6f) - .5f)*.45f);    // broken-up edges, not a smooth wash
    sand *= 1 - .85f*Smooth(.25f, .5f, slope);                                 // sand doesn't sit on steep faces
    sand *= 1 - Smooth(.2f, .5f, q.pool);                                      // or in the pools
    sand *= 1 - .85f*fmaxf(q.w[0], q.w[1]);                                    // or on the boulder and dark rock
    Color sc = Mix(Color{214,184,142,255}, Color{192,162,124,255}, Fbm(x*1.9f + 3, z*1.9f));
    sc = Mul(sc, .94f + .12f*Noise(x*22.0f, z*22.0f));                         // sand grain
    c = Mix(c, sc, .72f*sand*(1 - .45f*joint*fk));                            // sand thins out on plate rims, so flakes still show
    float light = .36f + .90f*fmaxf(0, Vector3DotProduct(n, Vector3Normalize(Vector3{ .25f, .8f, .5f })));
    return Mul(c, light*(.6f + .4f*ao));
}

// small ribbed cone shell
static void PlatLimpet(Builder &b, Vector3 o, float r, float yaw, int seed) {
    const int N = 12;
    Color pale = Mix(Color{196,178,150,255}, Color{222,210,190,255}, Hash(seed, 1));
    Color dark = Mix(Color{120,92,70,255}, Color{150,118,90,255}, Hash(seed, 2));
    float h = r*.6f;
    Vector3 apex = { o.x + cosf(yaw)*r*.15f, o.y + h, o.z + sinf(yaw)*r*.15f };
    for (int i = 0; i < N; i++) {
        float a0 = yaw + i*2*PI/N, a1 = yaw + (i + 1)*2*PI/N;
        Vector3 b0 = { o.x + cosf(a0)*r, o.y, o.z + sinf(a0)*r*.85f };
        Vector3 b1 = { o.x + cosf(a1)*r, o.y, o.z + sinf(a1)*r*.85f };
        Vector3 m0 = { o.x + cosf(a0)*r*.6f, o.y + h*.72f, o.z + sinf(a0)*r*.6f*.85f };
        Vector3 m1 = { o.x + cosf(a1)*r*.6f, o.y + h*.72f, o.z + sinf(a1)*r*.6f*.85f };
        Color k = (i % 2) ? pale : dark;
        b.Tri(b0, b1, m1, k); b.Tri(b0, m1, m0, k); b.Tri(m0, m1, apex, k);
        b.Tri(b1, b0, m1, k); b.Tri(m1, b0, m0, k); b.Tri(m1, m0, apex, k);
    }
}

// rounded cobble, smooth shaded, slightly flattened
static void PlatCobble(Builder &b, Vector3 o, float s, Color c1, Color c2, int seed) {
    const int N = 10, M = 6;
    Vector3 P[N + 1][M + 1]; Color C[N + 1][M + 1];
    Vector3 L = Vector3Normalize(Vector3{ .25f, .8f, .5f });
    for (int i = 0; i <= N; i++) for (int j = 0; j <= M; j++) {
        float a = (i % N)*2*PI/N, e = -.25f + j*(PI/2 + .25f)/M;
        float m = 1 + (Noise((i % N)*.8f + seed*3.1f, j*.8f + seed) - .5f)*.35f;
        Vector3 nn = { cosf(e)*cosf(a), sinf(e), cosf(e)*sinf(a) };
        P[i][j] = { o.x + nn.x*s*1.25f*m, o.y + nn.y*s*.7f*m, o.z + nn.z*s*m };
        C[i][j] = Mul(Mix(c1, c2, Noise(i*.7f + seed, j*.9f)), .5f + .6f*fmaxf(0, Vector3DotProduct(nn, L)));
    }
    for (int i = 0; i < N; i++) for (int j = 0; j < M; j++) {
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i][j + 1], C[i][j + 1]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]); b.Vert(P[i + 1][j], C[i + 1][j]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]); b.Vert(P[i][j + 1], C[i][j + 1]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j], C[i + 1][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]);
    }
}

static void RockPlatform(Builder &b) {
    PlatInit();
    // bounding box of the trimmed shelf, in world units
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (int k = 0; k < 64; k++) {
        float a = k*2*PI/64; Vector2 w = PlatToWorld(PLAT_CX + PLAT_RX*cosf(a), PLAT_CZ + PLAT_RZ*sinf(a));
        x0 = fminf(x0, w.x); x1 = fmaxf(x1, w.x); z0 = fminf(z0, w.y); z1 = fmaxf(z1, w.y);
    }
    x0 -= 1.5f; x1 += 1.5f; z0 -= 1.5f; z1 += 1.5f;
    const float STEP = .08f;
    const int NU = (int)((x1 - x0)/STEP), NV = (int)((z1 - z0)/STEP), S = NU + 1;
    vector<PlatV> Q((NU + 1)*(NV + 1)); vector<Vector3> P(Q.size());
    for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
        int k = j*S + i; Q[k] = PlatEval(x0 + i*STEP, z0 + j*STEP); P[k] = Q[k].p;
    }
    // wear the sharp steps down a little (also removes jagged riser edges)
    for (int pass = 0; pass < 2; pass++) {
        vector<float> Y(P.size());
        for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
            float a = 0; int cnt = 0;
            for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) {
                int ii = (int)Clamp((float)(i + di), 0, (float)NU), jj = (int)Clamp((float)(j + dj), 0, (float)NV);
                a += P[jj*S + ii].y; cnt++; }
            Y[j*S + i] = a/cnt; }
        for (size_t k = 0; k < P.size(); k++) P[k].y = Lerp(P[k].y, Y[k], .45f);
    }
    for (size_t k = 0; k < P.size(); k++) P[k].y += Q[k].fh;   // flaky plates go on AFTER smoothing, so their edges stay sharp
    // smooth normals + a cheap ambient occlusion (darker where lower than the surroundings)
    vector<Color> col(P.size());
    for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
        int k = j*S + i;
        int i0 = i > 0 ? i - 1 : 0, i1 = i < NU ? i + 1 : NU, j0 = j > 0 ? j - 1 : 0, j1 = j < NV ? j + 1 : NV;
        Vector3 n = Vector3CrossProduct(Vector3Subtract(P[j1*S + i], P[j0*S + i]), Vector3Subtract(P[j*S + i1], P[j*S + i0]));
        if (n.y < 0) n = Vector3Negate(n);
        n = Vector3Normalize(n);
        float avg = 0; int cnt = 0;
        for (int dj = -5; dj <= 5; dj += 1) for (int di = -5; di <= 5; di += 1) {
            int a = (int)Clamp((float)(i + di), 0, (float)NU), c2 = (int)Clamp((float)(j + dj), 0, (float)NV);
            avg += P[c2*S + a].y; cnt++;
        }
        float ao = Clamp(1 - (avg/cnt - P[k].y)*3.5f, .35f, 1.0f);
        col[k] = PlatColor(Q[k], n, ao);
    }
    for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) {
        int a = j*S + i, c = a + 1, d = a + S, e = d + 1;
        if (fmaxf(fmaxf(Q[a].sd, Q[c].sd), fmaxf(Q[d].sd, Q[e].sd)) < -.18f) continue; // nothing here
        int t[6] = { a, d, c, c, d, e };
        for (int m = 0; m < 6; m++) b.Vert(P[t[m]], col[t[m]]);             // both windings, so culling can't hide it
        for (int m = 0; m < 6; m += 3) { b.Vert(P[t[m]], col[t[m]]); b.Vert(P[t[m + 2]], col[t[m + 2]]); b.Vert(P[t[m + 1]], col[t[m + 1]]); }
    }
    // limpets on the grey shelf: {u, v, size} in photo pixels
    static const float lim[][3] = { {490,529,.17f}, {504,536,.15f}, {518,526,.13f}, {528,537,.19f}, {540,530,.12f},
                                    {512,549,.16f}, {525,555,.14f}, {539,547,.15f}, {498,544,.11f}, {481,538,.10f} };
    int n = 0;
    for (auto &q : lim) {
        Vector2 g = W(q[0], q[1], .30f); Vector2 w = PlatToWorld(g.x, g.y);
        PlatV s = PlatEval(w.x, w.y);
        if (s.w[2] > .35f && s.sd > .05f) PlatLimpet(b, Vector3{ s.p.x, s.p.y + s.fh - .02f, s.p.z }, q[2], Hash(n, 801)*6, n);
        n++;
    }
    // cobbles lying on the shelf and the sand beside it (never out in the water)
    for (int i = 0; i < 90; i++) {
        float x = Lerp(x0, x1, Hash(i, 821)), z = Lerp(z0, z1, Hash(i, 822));
        PlatV s = PlatEval(x, z);
        if (s.sd < -1.5f || s.sd > 3.5f || s.land < .5f || s.w[0] > .3f || s.w[1] > .3f) continue;
        if (s.pool > .1f) continue;
        float sz = .05f + .12f*powf(Hash(i, 823), 2.0f);
        float gy = s.sd > 0 ? s.p.y + s.fh : s.G;
        Color c1 = { 138, 128, 112, 255 }, c2 = { 176, 162, 140, 255 };
        if (Hash(i, 824) < .35f) { c1 = Color{ 128, 80, 64, 255 }; c2 = Color{ 160, 104, 84, 255 }; }
        if (Hash(i, 825) < .15f) { c1 = Color{ 70, 66, 62, 255 }; c2 = Color{ 104, 98, 90, 255 }; }
        PlatCobble(b, Vector3{ x, gy + sz*.25f, z }, sz, c1, c2, 30 + i);
    }
}
// =================== end FORESHORE ROCK SHELF ===================

// =================== RIGHT-HAND ROCK SHOALS (v1) ===================
// The two rock structures you outlined in red on the right of the photo:
//   A = the long, low, flat shelf out in the shallow water (pale top, pools, dark stepped front)
//   B = the big foreground rock (dark, pitted, layered, with the black boulder on it)
// Same style as the first rock shelf: flaky plates, jutting slabs and stepped edges. Colours are painted per vertex,
// no shader. SELF-CONTAINED: every name starts with Shl/SHL_ and it needs only what is already in your file
// (Hash, Noise, Fbm, Smooth, Mix, Mul, W, Sdf, Ground, Builder, Poly). It does NOT use any PLAT_ names.
//
// PLACEMENT. The outlines are traced in PHOTO pixels, so at 0/0 they sit where the photo has them. The defaults below
// are the first shelf's fitted position (X -4.5, Z -13.5) with X moved 2 units right, so the two don't touch: at the
// same numbers the first shelf's right end overlaps the left end of B. If your own PLAT_SHIFT_X / PLAT_SHIFT_Z are
// different, use  SHL_SHIFT_X = PLAT_SHIFT_X + 2  and  SHL_SHIFT_Z = PLAT_SHIFT_Z  to keep the photo's spacing.
static const float SHL_SHIFT_X = -1.5f;   // + = move right, - = move left
static const float SHL_SHIFT_Z = 0.0f;  // - = move further away from you, + = closer
static const float SHL_TURN    = 0.0f;    // radians, about the middle of the two structures
static const float SHL_FLAKE   = 1.0f;    // 0 = smooth, 1 = flaky, 1.6 = very flaky
static const float SHL_HEIGHT  = 1.0f;    // 1 = as in the photo, 1.5 = taller ledges

// Outlines from your drawing, in PHOTO PIXELS (u across, v down). The last points of each run off the photo's edge,
// so that part is my continuation.
static const float SHL_A[][2] = {
    {873,393}, {873,399}, {879,405}, {918,423}, {937,429}, {990,426},
    {1028,447}, {1053,450}, {1087,464}, {1148,477}, {1255,528}, {1282,536},
    {1318,538}, {1343,556}, {1385,560}, {1440,552}, {1492,533}, {1530,506},
    {1545,474}, {1520,446}, {1470,428}, {1410,418}, {1343,415}, {1281,410},
    {1206,388}, {1124,385}, {1065,373}, {1017,373}, {942,382}, {899,381},
    {883,385} };
static const float SHL_B[][2] = {
    {1343,581}, {1333,592}, {1324,628}, {1315,631}, {1293,624}, {1264,607},
    {1205,592}, {1152,553}, {1119,544}, {1100,533}, {1049,545}, {968,537},
    {922,543}, {855,574}, {844,576}, {833,584}, {854,626}, {885,638},
    {895,650}, {901,679}, {898,699}, {886,704}, {825,707}, {803,714},
    {788,714}, {758,733}, {756,755}, {742,790}, {736,830}, {752,872},
    {800,900}, {900,912}, {1040,905}, {1190,915}, {1340,900}, {1470,870},
    {1540,810}, {1560,740}, {1535,670}, {1490,620}, {1420,596} };
static Poly shlPoly[2];
static float shlCX = 0, shlCZ = 0;              // middle of both structures in their own layout
static float shlBed[2][48];                     // heights of the bedding planes
static const int SHL_NJ = 14;                   // slabs jutting out of each edge
static float shlJ[2][SHL_NJ][5];
struct ShlBump { float u, v, ru, rv, ang, h, p; };
static ShlBump shlBump[2];                      // 0 = black boulder, 1 = grey-green rock (both on B)

static void ShlInit() {
    for (int b = 0; b < 2; b++) {
        shlPoly[b].clear();
        if (b == 0) for (auto &p : SHL_A) shlPoly[b].push_back(W(p[0], p[1], .22f));
        else        for (auto &p : SHL_B) shlPoly[b].push_back(W(p[0], p[1], .22f));
    }
    float sx = 0, sz = 0; int n = 0;
    for (int b = 0; b < 2; b++) for (auto &p : shlPoly[b]) { sx += p.x; sz += p.y; n++; }
    shlCX = sx/n; shlCZ = sz/n;
    for (int b = 0; b < 2; b++) {
        shlBed[b][0] = 0;
        for (int i = 0; i + 1 < 48; i++) shlBed[b][i+1] = shlBed[b][i] + (b == 0 ? .07f : .13f)*(.45f + 1.3f*Hash(i, 931 + b));
        // jut-outs: slabs poking out of the outline here and there, long side along the edge
        int m = (int)shlPoly[b].size(); float cx = 0, cz = 0;
        for (auto &p : shlPoly[b]) { cx += p.x; cz += p.y; } cx /= m; cz /= m;
        for (int i = 0; i < SHL_NJ; i++) {
            int k = (int)((i + .6f*Hash(i, 951 + b))*m/SHL_NJ) % m;
            Vector2 a = shlPoly[b][k], c = shlPoly[b][(k + 1) % m];
            float tx = c.x - a.x, tz = c.y - a.y, tl = sqrtf(tx*tx + tz*tz) + 1e-4f; tx /= tl; tz /= tl;
            float ox = a.x - cx, oz = a.y - cz, ol = sqrtf(ox*ox + oz*oz) + 1e-4f; ox /= ol; oz /= ol; // outward
            float hl = .5f + 1.2f*Hash(i, 952 + b), hw = .25f + .35f*Hash(i, 953 + b), out = .25f + .4f*Hash(i, 954 + b);
            shlJ[b][i][0] = a.x + ox*out; shlJ[b][i][1] = a.y + oz*out; shlJ[b][i][2] = hl; shlJ[b][i][3] = hw;
            shlJ[b][i][4] = atan2f(tz, tx) + (Hash(i, 955 + b) - .5f)*.7f;
        }
    }
    shlBump[0] = { 1094, 585, 44, 26,  .10f, .46f, 2.6f };   // the black boulder
    shlBump[1] = {  918, 598, 50, 22, -.05f, .26f, 2.6f };   // grey-green rock on the left of B
}

// world <-> the structures' own layout
static Vector2 ShlToLocal(float x, float z) {
    float dx = x - shlCX - SHL_SHIFT_X, dz = z - shlCZ - SHL_SHIFT_Z, c = cosf(SHL_TURN), s = sinf(SHL_TURN);
    return { shlCX + dx*c + dz*s, shlCZ - dx*s + dz*c };
}
static Vector2 ShlToWorld(float lx, float lz) {
    float dx = lx - shlCX, dz = lz - shlCZ, c = cosf(SHL_TURN), s = sinf(SHL_TURN);
    return { shlCX + SHL_SHIFT_X + dx*c - dz*s, shlCZ + SHL_SHIFT_Z + dx*s + dz*c };
}
// the photo pixel a layout point corresponds to (so colours and blocks sit where the photo has them)
static Vector2 ShlPhoto(float lx, float lz) { float d = fmaxf(-lz, 1.0f); return { 672 + lx*811/d, 180 + 4.78f*811/d }; }

// signed distance (world units) to one structure's edge: positive on the rock, negative off it
static float ShlSd(int b, float lx, float lz) {
    Vector2 q = { lx + (Fbm(lx*.15f, lz*.15f) - .5f)*.9f + (Noise(lx*.55f + 4, lz*.55f) - .5f)*.35f,
                  lz + (Fbm(lx*.15f + 9, lz*.15f) - .5f)*.9f + (Noise(lx*.55f, lz*.55f + 8) - .5f)*.35f }; // ragged edge
    float s = Sdf(shlPoly[b], q);
    for (int i = 0; i < SHL_NJ; i++) { // slabs that stick out of the edge
        float dx = q.x - shlJ[b][i][0], dz = q.y - shlJ[b][i][1], c = cosf(shlJ[b][i][4]), sn = sinf(shlJ[b][i][4]);
        float a = fabsf(dx*c + dz*sn) - shlJ[b][i][2], e = fabsf(-dx*sn + dz*c) - shlJ[b][i][3];
        s = fmaxf(s, -fmaxf(a, e));
    }
    return s;
}

// snap a height to the bedding planes: wide gently tilted treads, then a short steep riser up to the next bed
static float ShlQuant(int b, float L) {
    if (L <= 0) return L;
    int k = 0;
    while (k < 46 && shlBed[b][k + 1] <= L) k++;
    float t = (L - shlBed[b][k])/(shlBed[b][k + 1] - shlBed[b][k]);
    return shlBed[b][k] + (shlBed[b][k + 1] - shlBed[b][k])*(.35f*t + .65f*Smooth(.78f, 1.0f, t));
}
static int ShlBedIdx(int b, float L) {
    if (L <= 0) return 0;
    int k = 0;
    while (k < 46 && shlBed[b][k + 1] <= L) k++;
    return k;
}

// nearest-point cells (straight-edged, angular): distance to the joint between cells + a cell id
static void ShlCells(float x, float z, float size, int seed, float *edge, int *id) {
    float px = x/size, pz = z/size; int ix = (int)floorf(px), iz = (int)floorf(pz);
    float d1 = 1e9f, d2 = 1e9f; int best = 0;
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        int cx = ix + a, cz = iz + b;
        float fx = cx + .15f + .7f*Hash(cx*7 + seed, cz*13 + 1), fz = cz + .15f + .7f*Hash(cx*5 + 3, cz*11 + seed);
        float d = (fx - px)*(fx - px) + (fz - pz)*(fz - pz);
        if (d < d1) { d2 = d1; d1 = d; best = (int)((unsigned)cx*73856093u ^ (unsigned)cz*19349663u ^ (unsigned)seed); }
        else if (d < d2) d2 = d;
    }
    *edge = (sqrtf(d2) - sqrtf(d1))*size; *id = best;
}
// flaky plates: nearest-point cells in PLATE units. Gives the plate's id, the distance to its joint, and the offset from its centre
static void ShlPlates(float px, float pz, int seed, float *edge, int *id, float *ox, float *oz) {
    int ix = (int)floorf(px), iz = (int)floorf(pz);
    float d1 = 1e9f, d2 = 1e9f, bx = 0, bz = 0; int best = 0;
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        int cx = ix + a, cz = iz + b;
        float fx = cx + .12f + .76f*Hash(cx*7 + seed, cz*13 + 1), fz = cz + .12f + .76f*Hash(cx*5 + 3, cz*11 + seed);
        float d = (fx - px)*(fx - px) + (fz - pz)*(fz - pz);
        if (d < d1) { d2 = d1; d1 = d; best = (int)((unsigned)cx*73856093u ^ (unsigned)cz*19349663u ^ (unsigned)seed); bx = px - fx; bz = pz - fz; }
        else if (d < d2) d2 = d;
    }
    *edge = sqrtf(d2) - sqrtf(d1); *id = best; *ox = bx; *oz = bz;
}

// 0..1 shape of a raised block (flat top, steep sides), measured on the photo pixels so it sits where you see it
static float ShlBumpShape(const ShlBump &k, float u, float v, float *hs) {
    float vc = k.v + (k.v - 180)*k.h/4.5f;
    float dx = u - k.u, dy = v - vc, c = cosf(k.ang), s = sinf(k.ang);
    float lx = (dx*c + dy*s)/k.ru, ly = (-dx*s + dy*c)/k.rv;
    float r = powf(powf(fabsf(lx), k.p) + powf(fabsf(ly), k.p), 1.0f/k.p);
    r *= 1 + (Fbm(u*.05f + k.u, v*.07f) - .5f)*.4f;
    float dome = sqrtf(fmaxf(0.0f, 1 - r*r));                                                      // round, steep only at the very edge
    float lump = 1 + (Fbm(u*.11f + k.u, v*.15f) - .5f)*.55f + (Noise(u*.32f + 3, v*.42f) - .5f)*.22f; // rough, broken surface
    *hs = powf(dome, .8f)*lump;
    return 1 - Smooth(.70f, 1.0f, r);                                                              // colour weight
}

struct ShlV { Vector3 p; float sd, crack, crack2, pool, w[2], lx, lz, u, v, G, fh, fe, fe2, ft, ft2; int body, bed; }; // one point

static ShlV ShlEval(float x, float z) {
    ShlV r;
    Vector2 L0 = ShlToLocal(x, z); float lx = L0.x, lz = L0.y;
    Vector2 uv = ShlPhoto(lx, lz); float u = uv.x, v = uv.y;
    float s0 = ShlSd(0, lx, lz), s1 = ShlSd(1, lx, lz);
    int b = s0 >= s1 ? 0 : 1; float l = fmaxf(s0, s1);
    // plates: big ones are real geometry (wider than deep), small flakes only change the colour
    float fe, fox, foz, fe2, fox2, foz2; int fid, fid2;
    ShlPlates(lx/.9f, lz/.5f, 41 + b*9, &fe, &fid, &fox, &foz);
    ShlPlates(lx/.34f, lz/.2f, 57 + b*9, &fe2, &fid2, &fox2, &foz2);
    float fl = fminf(SHL_FLAKE, 2.0f);
    l += (Hash(fid, 75) - .5f)*.30f*fl*(1 - Smooth(0, 1.0f, fabsf(l))); // the rim is chipped plate by plate
    float G = Ground(x, z, 0), base = fmaxf(G, .02f);          // a hair above the water, so the rim can't flicker
    float land = Smooth(-.06f, .22f, G);                       // 1 where the ground under the rock is dry sand
    float amp = .4f + .6f*Smooth(0, 3, l);                     // flatter near the rim
    float Lh;
    if (b == 0) { // A: a long flat shelf, a little above the water
        Lh = .24f + .03f*Smooth(0, 4, l) + (Fbm(lx*.07f + 3, lz*.07f) - .5f)*.10f*amp + (Fbm(lx*.5f, lz*.5f + 5) - .5f)*.012f;
    } else {      // B: low and awash on the left, rising toward the near right corner
        float rise = Smooth(540, 790, v)*Smooth(760, 1150, u);
        Lh = .09f + .26f*rise + .03f*Smooth(0, 4, l) + (Fbm(lx*.09f + 8, lz*.09f)- .5f)*.16f*amp + (Fbm(lx*.5f + 3, lz*.5f) - .5f)*.03f;
    }
    float e1, e2; int id1, id2;
    ShlCells(lx, lz, 3.0f, 11 + b, &e1, &id1); ShlCells(lx, lz, 7.0f, 29 + b, &e2, &id2);
    Lh += ((Hash(id1, 2) - .5f)*.07f + (Hash(id2, 3) - .5f)*.09f)*amp;
    // shallow pools on A (photo pixels): centre u, v, radii
    static const float pl[][4] = { {1090, 413, 55, 6}, {1225, 422, 42, 5}, {985, 402, 30, 4} };
    float pool = 0;
    if (b == 0) for (auto &q : pl) {
        float rr = sqrtf((u - q[0])*(u - q[0])/(q[2]*q[2]) + (v - q[1])*(v - q[1])/(q[3]*q[3])) + (Fbm(u*.08f, v*.2f) - .5f)*.5f;
        pool = fmaxf(pool, 1 - Smooth(.6f, 1.0f, rr));
    }
    Lh -= .10f*pool;
    r.bed = ShlBedIdx(b, Lh);
    float h = ShlQuant(b, Lh) + (Noise(lx*2.5f, lz*2.5f) - .5f)*.012f;
    r.crack = (1 - Smooth(0, .11f, e1))*(Hash(id1, 5) > (b == 0 ? .68f : .45f) ? 1.0f : 0.0f);
    r.crack2 = (1 - Smooth(0, .16f, e2))*(Hash(id2, 6) > .35f ? 1.0f : 0.0f);
    for (int i = 0; i < 2; i++) {
        float hs = 0; r.w[i] = ShlBumpShape(shlBump[i], u, v, &hs);
        if (b == 1) h += shlBump[i].h*hs; else r.w[i] = 0;
    }
    h *= SHL_HEIGHT;
    // the edge: over water it steps down in a few ledges; over sand it just disappears under the sand
    float le = l + (Noise(lx*.9f + 2, lz*.9f) - .5f)*.5f;
    float s3 = Clamp(le/1.3f, 0, 1)*3, fk = floorf(s3);
    float stepped = (fk + Smooth(.55f, 1.0f, s3 - fk))/3.0f;
    float ramp = Lerp(stepped, Smooth(0, .7f, l), land);
    float top = fmaxf(base + h*ramp, G + .03f);                // never under the sand
    float y = Lerp(G - .25f, top, Smooth(-.16f, .06f, l));     // hidden under the sea floor outside the rock
    // plate heights: added AFTER the mesh is smoothed, so the plate edges stay sharp. None in pools, on blocks, outside.
    float fa = Hash(fid, 72)*2*PI;
    float patchy = .35f + .65f*Smooth(.30f, .58f, Fbm(lx*.12f + 50, lz*.12f));
    float fh = ((Hash(fid, 71) - .5f)*.085f + (fox*cosf(fa) + foz*sinf(fa))*.04f)*patchy*fl*(b == 0 ? .7f : 1.3f);
    fh *= Smooth(0, .3f, l)*(1 - Smooth(.1f, .5f, pool))*(1 - .6f*fmaxf(r.w[0], r.w[1]));
    r.p = Vector3{ x, y, z }; r.sd = l; r.pool = pool; r.lx = lx; r.lz = lz; r.u = u; r.v = v; r.G = G; r.body = b;
    r.fh = fh; r.fe = fe; r.fe2 = fe2; r.ft = Hash(fid, 73); r.ft2 = Hash(fid2, 74);
    return r;
}

static Color ShlColor(const ShlV &q, Vector3 n, float ao) {
    float x = q.lx, z = q.lz, y = q.p.y, u = q.u, v = q.v;
    float t1 = Fbm(x*.55f, z*.55f), t2 = Fbm(x*.9f + 7, z*.9f), t3 = Fbm(x*.25f + 40, z*.25f);
    float slope = 1 - n.y, riser = Smooth(.22f, .55f, slope);
    float fk = Clamp(SHL_FLAKE, 0.0f, 2.0f)*(.35f + .65f*Smooth(.30f, .58f, Fbm(x*.12f + 50, z*.12f)));
    if (q.body == 0) fk *= .65f;
    Color c;
    if (q.body == 0) {
        // A: pale grey-tan top, darker patches, big pale lichen patches, a dark weathered rim, dark risers
        c = Mix(Color{156,148,136,255}, Color{122,114,104,255}, Smooth(.35f, .65f, t1));
        c = Mix(c, Color{96,86,76,255}, .55f*Smooth(.46f, .70f, t2));
        c = Mix(c, Color{196,188,176,255}, .45f*Smooth(.50f, .66f, t3));
        c = Mix(c, Color{66,58,50,255}, .70f*(1 - Smooth(0, 1.1f, q.sd)));
        c = Mix(c, Color{58,50,44,255}, .85f*riser);
    } else {
        // B: brown-grey pitted rock, darker patches, pale barnacle specks, dark risers
        c = Mix(Color{150,132,112,255}, Color{116,102,86,255}, Smooth(.35f, .65f, t1));
        c = Mix(c, Color{70,60,50,255}, .62f*Smooth(.46f, .70f, t2));
        c = Mix(c, Color{186,172,152,255}, .45f*Smooth(.52f, .68f, t3));
        c = Mix(c, Color{178,168,152,255}, .55f*Smooth(.82f, .92f, Noise(x*24.0f, z*24.0f)));  // barnacle specks
        c = Mul(c, 1 - .30f*Smooth(.64f, .82f, Noise(x*11.0f + 4, z*11.0f)));                   // pits
        c = Mix(c, Color{52,44,38,255}, .85f*riser);
    }
    // every bed has its own tint, so the ledges read as separate layers
    c = Mul(c, .88f + .24f*Hash(q.bed, 61 + q.body));
    c = Mix(c, Color{140,120,100,255}, .18f*Hash(q.bed, 62 + q.body));
    // flaky plates: a tint each, a dark joint around it, a lighter chipped rim; small flakes on top
    c = Mul(c, 1 + (.86f + .28f*q.ft - 1)*fk);
    c = Mix(c, Color{150,132,112,255}, .20f*Smooth(.62f, .85f, q.ft2)*fk);
    c = Mix(c, Color{84,64,52,255}, .20f*Smooth(.70f, .90f, q.ft)*fk);
    float joint = 1 - Smooth(0, .09f, q.fe), joint2 = (1 - Smooth(0, .10f, q.fe2))*(q.ft2 > .35f ? 1.0f : 0.0f);
    c = Mul(c, 1 - .50f*joint*fk - .28f*joint2*fk);
    c = Mul(c, 1 + .16f*Smooth(.09f, .18f, q.fe)*(1 - Smooth(.18f, .34f, q.fe))*fk);
    // joints (thin and wide cracks)
    float cr = fmaxf(q.crack*.8f, q.crack2);
    c = Mul(c, 1 - (q.body == 0 ? .24f : .40f)*cr);
    // the blocks on B
    float g = Fbm(x*3.1f, z*3.1f);
    Color dk = Mix(Color{34,32,32,255}, Color{86,80,74,255}, Smooth(.4f, .8f, g));
    dk = Mul(dk, 1 - .35f*Smooth(.62f, .8f, Noise(x*10, z*10)));
    Color gr = Mix(Color{104,104,92,255}, Color{138,132,114,255}, Smooth(.3f, .7f, g));
    gr = Mix(gr, Color{96,104,66,255}, .35f*Smooth(.5f, .7f, Fbm(x*1.6f + 4, z*1.6f)));
    c = Mix(c, dk, Smooth(.20f, .55f, q.w[0]));
    c = Mix(c, gr, Smooth(.20f, .55f, q.w[1]));
    c = Mix(c, Color{64,66,58,255}, .72f*Smooth(.2f, .7f, q.pool));             // shallow pools: dark wet rock
    c = Mix(c, Color{100,104,66,255}, .32f*(1 - Smooth(.05f, .30f, y)));        // olive weed at the waterline
    c = Mul(c, .70f + .30f*Smooth(.05f, .50f, y));                              // wet and dark low down
    c = Mul(c, .90f + .20f*Fbm(x*6.0f, z*6.0f));                                // grain
    c = Mul(c, .93f + .14f*Noise(x*16.0f, z*16.0f));                            // fine speckle
    float light = .36f + .90f*fmaxf(0, Vector3DotProduct(n, Vector3Normalize(Vector3{ .25f, .8f, .5f })));
    return Mul(c, light*(.6f + .4f*ao));
}

// rounded cobble, smooth shaded, slightly flattened
static void ShlCobble(Builder &b, Vector3 o, float s, Color c1, Color c2, int seed) {
    const int N = 10, M = 6;
    Vector3 P[N + 1][M + 1]; Color C[N + 1][M + 1];
    Vector3 L = Vector3Normalize(Vector3{ .25f, .8f, .5f });
    for (int i = 0; i <= N; i++) for (int j = 0; j <= M; j++) {
        float a = (i % N)*2*PI/N, e = -.25f + j*(PI/2 + .25f)/M;
        float m = 1 + (Noise((i % N)*.8f + seed*3.1f, j*.8f + seed) - .5f)*.35f;
        Vector3 nn = { cosf(e)*cosf(a), sinf(e), cosf(e)*sinf(a) };
        P[i][j] = { o.x + nn.x*s*1.25f*m, o.y + nn.y*s*.7f*m, o.z + nn.z*s*m };
        C[i][j] = Mul(Mix(c1, c2, Noise(i*.7f + seed, j*.9f)), .5f + .6f*fmaxf(0, Vector3DotProduct(nn, L)));
    }
    for (int i = 0; i < N; i++) for (int j = 0; j < M; j++) {
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i][j + 1], C[i][j + 1]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]); b.Vert(P[i + 1][j], C[i + 1][j]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]); b.Vert(P[i][j + 1], C[i][j + 1]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j], C[i + 1][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]);
    }
}

static void RockShoals(Builder &b) {
    ShlInit();
    // bounding box of both structures, in world units
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (int k = 0; k < 2; k++) for (auto &p : shlPoly[k]) {
        Vector2 w = ShlToWorld(p.x, p.y);
        x0 = fminf(x0, w.x); x1 = fmaxf(x1, w.x); z0 = fminf(z0, w.y); z1 = fmaxf(z1, w.y);
    }
    x0 -= 2.0f; x1 += 2.0f; z0 -= 2.0f; z1 += 2.0f;
    const float STEP = .06f;
    const int NU = (int)((x1 - x0)/STEP), NV = (int)((z1 - z0)/STEP), S = NU + 1;
    vector<ShlV> Q((NU + 1)*(NV + 1)); vector<Vector3> P(Q.size());
    for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
        int k = j*S + i; Q[k] = ShlEval(x0 + i*STEP, z0 + j*STEP); P[k] = Q[k].p;
    }
    // wear the sharp steps down a little (also removes jagged riser edges)
    for (int pass = 0; pass < 2; pass++) {
        vector<float> Y(P.size());
        for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
            float a = 0; int cnt = 0;
            for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) {
                int ii = (int)Clamp((float)(i + di), 0, (float)NU), jj = (int)Clamp((float)(j + dj), 0, (float)NV);
                a += P[jj*S + ii].y; cnt++; }
            Y[j*S + i] = a/cnt; }
        for (size_t k = 0; k < P.size(); k++) P[k].y = Lerp(P[k].y, Y[k], .45f);
    }
    for (size_t k = 0; k < P.size(); k++) P[k].y += Q[k].fh;   // flaky plates go on AFTER smoothing, so their edges stay sharp
    // smooth normals + a cheap ambient occlusion (darker where lower than the surroundings)
    vector<Color> col(P.size());
    for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
        int k = j*S + i;
        int i0 = i > 0 ? i - 1 : 0, i1 = i < NU ? i + 1 : NU, j0 = j > 0 ? j - 1 : 0, j1 = j < NV ? j + 1 : NV;
        Vector3 n = Vector3CrossProduct(Vector3Subtract(P[j1*S + i], P[j0*S + i]), Vector3Subtract(P[j*S + i1], P[j*S + i0]));
        if (n.y < 0) n = Vector3Negate(n);
        n = Vector3Normalize(n);
        float avg = 0; int cnt = 0;
        for (int dj = -5; dj <= 5; dj += 1) for (int di = -5; di <= 5; di += 1) {
            int a = (int)Clamp((float)(i + di), 0, (float)NU), c2 = (int)Clamp((float)(j + dj), 0, (float)NV);
            avg += P[c2*S + a].y; cnt++;
        }
        float ao = Clamp(1 - (avg/cnt - P[k].y)*3.5f, .35f, 1.0f);
        col[k] = ShlColor(Q[k], n, ao);
    }
    for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) {
        int a = j*S + i, c = a + 1, d = a + S, e = d + 1;
        if (fmaxf(fmaxf(Q[a].sd, Q[c].sd), fmaxf(Q[d].sd, Q[e].sd)) < -.18f) continue; // nothing here
        int t[6] = { a, d, c, c, d, e };
        for (int m = 0; m < 6; m++) b.Vert(P[t[m]], col[t[m]]);             // both windings, so culling can't hide it
        for (int m = 0; m < 6; m += 3) { b.Vert(P[t[m]], col[t[m]]); b.Vert(P[t[m + 2]], col[t[m + 2]]); b.Vert(P[t[m + 1]], col[t[m + 1]]); }
    }
    // cobbles lying on B (never in the water, never on the blocks)
    for (int i = 0; i < 260; i++) {
        float x = Lerp(x0, x1, Hash(i, 821)), z = Lerp(z0, z1, Hash(i, 822));
        ShlV s = ShlEval(x, z);
        if (s.body != 1 || s.sd < .3f || s.w[0] > .15f || s.w[1] > .15f) continue;
        float sz = .04f + .10f*powf(Hash(i, 823), 2.0f);
        Color c1 = { 126, 112, 96, 255 }, c2 = { 168, 154, 134, 255 };
        if (Hash(i, 824) < .25f) { c1 = Color{ 84, 68, 56, 255 }; c2 = Color{ 118, 98, 82, 255 }; }
        if (Hash(i, 825) < .18f) { c1 = Color{ 60, 56, 52, 255 }; c2 = Color{ 96, 90, 82, 255 }; }
        ShlCobble(b, Vector3{ x, s.p.y + s.fh + sz*.2f, z }, sz, c1, c2, 30 + i);
    }
}
// =================== end RIGHT-HAND ROCK SHOALS ===================

// =================== SHALLOW-WATER STONES (v1) ===================
// The rounded stones lying in the clear shallow water in front of the big foreground rock (structure B), which
// you zoomed in on: a big grey rock with a little orange weed on it, a pale round stone, a brown elongated stone,
// a reddish stone, a dark barnacled rock, small pebbles, and a mat of green algae.
// Rounded, smooth-shaded stones (not flat slabs), colours painted per vertex, no shader.
//
// THIS BLOCK FOLLOWS YOUR ROCK SHOALS: it is placed through the same SHL_SHIFT_X / SHL_SHIFT_Z / SHL_TURN numbers,
// so wherever you moved the foreground rock, these stones stay where they are in the photo relative to it.
// Paste it AFTER the rock shoals block (it uses ShlInit, ShlToWorld, ShlEval and SHL_TURN from that block).
// Everything here is named Stn/STN_, so it can't clash with your other code.
// Needs only what is already in your file: Hash, Noise, Fbm, Smooth, Mix, Mul, W, Ground, Builder.
static const float STN_SIZE    = 1.0f;   // scale of every stone: 1 = as in the photo, 1.3 = bigger
static const float STN_PEBBLES = 1.0f;   // loose pebbles and algae tufts: 0 = none, 1 = default, 2 = lots

// u, v = where its middle shows in the PHOTO (pixels), wpx = its width in photo pixels, asp = depth / width,
// hf = height / half-width, ang = turn, rough = lumpiness, flat = flat top (0 round .. 1 flat),
// sq = squareness (2 = oval), pits = how pitted, seed, kind (0 big grey, 1 pale, 2 brown, 3 reddish, 4 dark barnacled, 5 pebble)
struct StnRock { float u, v, wpx, asp, hf, ang, rough, flat, sq, pits; int seed, kind; };
static const int STN_NR = 10;
static StnRock stnRock[STN_NR];

static void StnInit() {
    static const StnRock t[STN_NR] = {
        { 887, 606, 100, .55f, .42f,  .05f, .20f, .55f, 2.6f, .9f, 1, 0 },   // big grey rounded rock (orange weed on top)
        { 926, 631,  54, .55f, .38f, -.20f, .15f, .50f, 2.3f, .8f, 2, 1 },   // pale round stone
        { 975, 632,  48, .50f, .30f,  .35f, .20f, .60f, 3.0f, .3f, 3, 2 },   // brown elongated stone with a shallow hollow
        { 952, 608,  30, .60f, .35f,  .50f, .18f, .40f, 2.4f, .4f, 4, 3 },   // reddish stone
        {1009, 561,  78, .45f, .32f,  .00f, .24f, .50f, 2.8f, .9f, 5, 4 },   // dark pitted mass, left of the black boulder
        { 887, 643,  30, .60f, .36f,  .10f, .15f, .50f, 2.3f, .7f, 6, 1 },   // pale stone, lower left
        {1038, 652,  34, .55f, .40f, -.30f, .22f, .45f, 2.5f, .9f, 7, 4 },   // dark barnacled rock, lower right
        { 986, 654,  18, .60f, .34f,  .20f, .14f, .50f, 2.3f, .5f, 8, 1 },   // small pale cobble
        { 916, 572,  11, .75f, .55f,  .00f, .14f, .30f, 2.2f, .0f, 9, 5 },   // small dark pebble
        { 904, 566,   7, .75f, .55f,  .00f, .14f, .30f, 2.2f, .0f, 10, 5 } };
    for (int i = 0; i < STN_NR; i++) stnRock[i] = t[i];
}

// size and resting place of a stone: it sits on the sea floor, or on the rock shelf where it lies on one
static void StnFrame(const StnRock &k, Vector3 *o, float *rx, float *rz, float *ht) {
    float unit = 4.88f/(k.v - 180);                         // world units per photo pixel at its distance
    *rx = .5f*k.wpx*unit*STN_SIZE; *rz = *rx*k.asp; *ht = *rx*k.hf;
    Vector2 g = W(k.u, k.v, .12f); Vector2 w = ShlToWorld(g.x, g.y);
    ShlV s = ShlEval(w.x, w.y);
    float base = Lerp(s.G, s.p.y + s.fh, Smooth(-.1f, .35f, s.sd));
    *o = Vector3{ w.x, base - .04f*(*ht), w.y };
}

// how much a point (direction d from the stone's middle) is dented: small pits, plus one shallow hollow on the brown stone
static float StnDent(const StnRock &k, Vector3 d) {
    float s = k.seed*5.1f;
    float pit = Smooth(.68f, .80f, Noise(d.x*6.5f + s, d.z*6.5f + d.y*3.0f))*Smooth(.15f, .55f, d.y)*k.pits;
    float hol = 0;
    if (k.kind == 2) { float dd = sqrtf((d.x + .25f)*(d.x + .25f) + (d.z*1.4f - .1f)*(d.z*1.4f - .1f)); hol = (1 - Smooth(.15f, .42f, dd))*Smooth(.3f, .7f, d.y); }
    return fminf(pit + hol*.9f, 1.0f);
}

static Vector3 StnLocal(const StnRock &k, float rx, float rz, float ht, float a, float lat) {
    float ca = cosf(a), sa = sinf(a), cb = cosf(lat), sb = sinf(lat), s = k.seed*7.3f;
    float sq = powf(powf(fabsf(ca), k.sq) + powf(fabsf(sa), k.sq), -1.0f/k.sq);   // squarish outline
    Vector3 d = { cb*ca, sb, cb*sa };
    float lump = (Fbm(d.x*1.8f + s, d.z*1.8f + d.y*1.4f + s*.6f) - .5f)*k.rough
               + (Fbm(d.x*4.5f + s, d.z*4.5f + d.y*2.0f + 11.0f) - .5f)*k.rough*.45f;
    float m = 1 + lump;
    float top = sb >= 0 ? powf(sb, 1.0f - .55f*k.flat) : sb*.35f;                   // rounded/flat top above, short buried skirt below
    float y = top*ht*m - StnDent(k, Vector3{ d.x, fmaxf(sb, 0.0f), d.z })*ht*.30f;
    return Vector3{ cb*ca*sq*rx*m, y, cb*sa*sq*rz*m };
}

static Color StnColor(const StnRock &k, Vector3 d, float fh) {
    float s = k.seed*5.1f;
    float t1 = Fbm(d.x*1.6f + s, d.z*1.6f + d.y*1.2f), t2 = Fbm(d.x*3.4f + s + 9, d.z*3.4f + d.y*2.6f);
    float dent = StnDent(k, Vector3{ d.x, fmaxf(d.y, 0.0f), d.z });
    float low = 1 - Smooth(.05f, .45f, fh);                                          // the lower part of the stone
    Color c;
    if (k.kind == 0) {         // big grey rock: grey-tan, sandy top patches, olive-brown patches, green weed low down
        c = Mix(Color{106,100,84,255}, Color{142,134,110,255}, Smooth(.3f, .7f, t1));
        c = Mix(c, Color{176,160,128,255}, .35f*Smooth(.6f, .78f, t2)*Smooth(.4f, .8f, fh));
        c = Mix(c, Color{66,60,46,255}, .60f*Smooth(.5f, .7f, Fbm(d.x*2.4f + s + 3, d.z*2.4f)));
        c = Mul(c, 1 - .30f*Smooth(.70f, .85f, Noise(d.x*16.0f + s, d.z*16.0f + d.y*12.0f)));   // dark flecks
        c = Mix(c, Color{92,104,58,255}, .50f*low*(.6f + .4f*t2));
    } else if (k.kind == 1) {  // pale round stone: pale grey-beige, darker hollows, faint pink
        c = Mix(Color{136,128,110,255}, Color{166,156,134,255}, Smooth(.3f, .7f, t1));
        c = Mix(c, Color{118,104,84,255}, .35f*Smooth(.5f, .72f, t2));
        c = Mix(c, Color{170,148,132,255}, .22f*Smooth(.6f, .8f, Noise(d.x*5.0f + s, d.z*5.0f)));
        c = Mix(c, Color{96,106,60,255}, .28f*low);
    } else if (k.kind == 2) {  // brown elongated stone, dark hollow
        c = Mix(Color{104,86,72,255}, Color{136,112,92,255}, Smooth(.3f, .7f, t1));
        c = Mix(c, Color{70,58,50,255}, .50f*Smooth(.5f, .72f, t2));
        c = Mix(c, Color{96,106,60,255}, .25f*low);
    } else if (k.kind == 3) {  // reddish stone: rust patches
        c = Mix(Color{112,88,78,255}, Color{142,108,92,255}, Smooth(.3f, .7f, t1));
        c = Mix(c, Color{132,90,66,255}, .30f*Smooth(.55f, .75f, t2));
        c = Mix(c, Color{96,106,60,255}, .25f*low);
    } else if (k.kind == 4) {  // dark barnacled rock: near black, pale barnacle specks
        c = Mix(Color{58,54,50,255}, Color{98,92,84,255}, Smooth(.3f, .75f, t1));
        c = Mix(c, Color{196,188,174,255}, .70f*Smooth(.82f, .90f, Noise(d.x*30.0f + s, d.z*30.0f + d.y*22.0f)));
        c = Mix(c, Color{84,90,56,255}, .25f*low);
    } else {                   // small dark pebble
        c = Mix(Color{92,64,56,255}, Color{56,46,42,255}, Smooth(.3f, .7f, t1));
    }
    c = Mul(c, 1 - .42f*dent);                                                       // pits and hollows are dark
    c = Mul(c, .62f + .38f*Smooth(-.05f, .40f, fh));                                 // darker and wetter low down
    return Mul(c, .88f + .24f*Fbm(d.x*7.0f + s, d.z*7.0f + d.y*5.0f));               // grain
}

static void StnBuild(Builder &b, const StnRock &k) {
    Vector3 o; float rx, rz, ht; StnFrame(k, &o, &rx, &rz, &ht);
    const int N = k.kind == 5 ? 10 : 28, M = k.kind == 5 ? 6 : 16;
    const float L0 = -.55f, L1 = PI/2;
    float th = k.ang + SHL_TURN, ct = cosf(th), st = sinf(th);
    vector<Vector3> p((N + 1)*(M + 1)), loc(p.size()), nrm(p.size(), Vector3{ 0, 0, 0 });
    vector<Color> col(p.size());
    auto id = [&](int i, int j) { return (i % N)*(M + 1) + j; };
    for (int i = 0; i < N; i++) for (int j = 0; j <= M; j++) {
        float a = i*2*PI/N, lat = Lerp(L0, L1, (float)j/M);
        Vector3 q = StnLocal(k, rx, rz, ht, a, lat); loc[id(i, j)] = q;
        p[id(i, j)] = Vector3{ o.x + q.x*ct - q.z*st, o.y + q.y, o.z + q.x*st + q.z*ct };   // turn to match the shoals
    }
    for (int i = 0; i < N; i++) for (int j = 0; j < M; j++) {                              // smooth normals
        int v0 = id(i, j), v1 = id(i + 1, j), v2 = id(i + 1, j + 1), v3 = id(i, j + 1);
        Vector3 n1 = Vector3CrossProduct(Vector3Subtract(p[v1], p[v0]), Vector3Subtract(p[v2], p[v0]));
        Vector3 n2 = Vector3CrossProduct(Vector3Subtract(p[v2], p[v0]), Vector3Subtract(p[v3], p[v0]));
        nrm[v0] = Vector3Add(nrm[v0], Vector3Add(n1, n2)); nrm[v1] = Vector3Add(nrm[v1], n1);
        nrm[v2] = Vector3Add(nrm[v2], Vector3Add(n1, n2)); nrm[v3] = Vector3Add(nrm[v3], n2);
    }
    Vector3 pole = { 0, 0, 0 };
    for (int i = 0; i < N; i++) pole = Vector3Add(pole, nrm[id(i, M)]);
    for (int i = 0; i < N; i++) nrm[id(i, M)] = pole;
    Vector3 mid = { o.x, o.y + ht*.3f, o.z }, L = Vector3Normalize(Vector3{ .25f, .8f, .5f });
    for (int i = 0; i < N; i++) for (int j = 0; j <= M; j++) {
        int v = id(i, j);
        Vector3 n = Vector3Normalize(nrm[v]);
        if (Vector3DotProduct(n, Vector3Subtract(p[v], mid)) < 0) n = Vector3Negate(n);          // always point outward
        Vector3 d = Vector3Normalize(Vector3{ loc[v].x/rx, loc[v].y/fmaxf(ht, 1e-3f), loc[v].z/rz });
        Color c = StnColor(k, d, Clamp(loc[v].y/fmaxf(ht, 1e-3f), 0.0f, 1.2f));
        col[v] = Mul(c, .5f + .6f*fmaxf(0, Vector3DotProduct(n, L)));
    }
    for (int i = 0; i < N; i++) for (int j = 0; j < M; j++) {                                  // both windings, so culling can't hide it
        int v0 = id(i, j), v1 = id(i + 1, j), v2 = id(i + 1, j + 1), v3 = id(i, j + 1);
        int t[6] = { v0, v1, v2, v0, v2, v3 };
        for (int m = 0; m < 6; m++) b.Vert(p[t[m]], col[t[m]]);
        for (int m = 0; m < 6; m += 3) { b.Vert(p[t[m]], col[t[m]]); b.Vert(p[t[m + 2]], col[t[m + 2]]); b.Vert(p[t[m + 1]], col[t[m + 1]]); }
    }
}

// a small orange-brown weed blade, a few thin segments, leaning and waving a little
static void StnFrond(Builder &b, Vector3 o, float h, float yaw, float lean, float w0, int seed) {
    const int S = 6;
    Vector3 P[S + 1]; float wd[S + 1];
    float cy = cosf(yaw), sy = sinf(yaw), px = -sy, pz = cy;
    for (int i = 0; i <= S; i++) {
        float t = (float)i/S, bend = lean*t*t + .05f*sinf(t*5 + seed);
        P[i] = Vector3{ o.x + cy*bend, o.y + h*t, o.z + sy*bend };
        wd[i] = w0*(1 - t*.85f)*(1 + .3f*sinf(t*9 + seed*2));
    }
    for (int i = 0; i < S; i++) {
        float t0 = (float)i/S, t1 = (float)(i + 1)/S;
        Color c0 = Mix(Color{142,88,58,255}, Color{196,134,92,255}, t0), c1 = Mix(Color{142,88,58,255}, Color{196,134,92,255}, t1);
        Vector3 a0 = { P[i].x - px*wd[i], P[i].y, P[i].z - pz*wd[i] }, a1 = { P[i].x + px*wd[i], P[i].y, P[i].z + pz*wd[i] };
        Vector3 b0 = { P[i + 1].x - px*wd[i + 1], P[i + 1].y, P[i + 1].z - pz*wd[i + 1] }, b1 = { P[i + 1].x + px*wd[i + 1], P[i + 1].y, P[i + 1].z + pz*wd[i + 1] };
        b.Vert(a0, c0); b.Vert(a1, c0); b.Vert(b1, c1);   b.Vert(a0, c0); b.Vert(b1, c1); b.Vert(b0, c1);
        b.Vert(a0, c0); b.Vert(b1, c1); b.Vert(a1, c0);   b.Vert(a0, c0); b.Vert(b0, c1); b.Vert(b1, c1);
    }
}

// small rounded pebble or algae tuft, smooth shaded, flattened by `flat` (1 = normal, .5 = half height)
static void StnMini(Builder &b, Vector3 o, float s, Color c1, Color c2, int seed, float flat) {
    const int N = 10, M = 6;
    Vector3 P[N + 1][M + 1]; Color C[N + 1][M + 1];
    Vector3 L = Vector3Normalize(Vector3{ .25f, .8f, .5f });
    for (int i = 0; i <= N; i++) for (int j = 0; j <= M; j++) {
        float a = (i % N)*2*PI/N, e = -.25f + j*(PI/2 + .25f)/M;
        float m = 1 + (Noise((i % N)*.8f + seed*3.1f, j*.8f + seed) - .5f)*.35f;
        Vector3 nn = { cosf(e)*cosf(a), sinf(e), cosf(e)*sinf(a) };
        P[i][j] = Vector3{ o.x + nn.x*s*1.25f*m, o.y + nn.y*s*.7f*flat*m, o.z + nn.z*s*m };
        C[i][j] = Mul(Mix(c1, c2, Noise(i*.7f + seed, j*.9f)), .5f + .6f*fmaxf(0, Vector3DotProduct(nn, L)));
    }
    for (int i = 0; i < N; i++) for (int j = 0; j < M; j++) {
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i][j + 1], C[i][j + 1]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]); b.Vert(P[i + 1][j], C[i + 1][j]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]); b.Vert(P[i][j + 1], C[i][j + 1]);
        b.Vert(P[i][j], C[i][j]); b.Vert(P[i + 1][j], C[i + 1][j]); b.Vert(P[i + 1][j + 1], C[i + 1][j + 1]);
    }
}

// is the photo pixel (u, v) covered by one of the big stones?
static bool StnCovered(float u, float v, float grow) {
    for (int i = 0; i < 9; i++) {
        const StnRock &k = stnRock[i];
        float ex = (u - k.u)/(k.wpx*.5f*grow), ey = (v - k.v)/(k.wpx*.5f*fmaxf(k.asp, .4f)*1.15f*grow);
        if (ex*ex + ey*ey < 1) return true;
    }
    return false;
}
// resting height of something small at photo pixel (u, v)
static Vector3 StnSpot(float u, float v) {
    Vector2 g = W(u, v, .10f); Vector2 w = ShlToWorld(g.x, g.y);
    ShlV s = ShlEval(w.x, w.y);
    return Vector3{ w.x, Lerp(s.G, s.p.y + s.fh, Smooth(-.1f, .35f, s.sd)), w.y };
}

static void ShoalStones(Builder &b) {
    ShlInit(); StnInit();
    for (int i = 0; i < STN_NR; i++) StnBuild(b, stnRock[i]);

    // the little orange weed on top of the big grey rock
    {
        Vector3 o; float rx, rz, ht; StnFrame(stnRock[0], &o, &rx, &rz, &ht);
        Vector2 g = W(874, 578, .30f); Vector2 w = ShlToWorld(g.x, g.y);
        float dx = (w.x - o.x)/rx, dz = (w.y - o.z)/rz, q = fminf(dx*dx + dz*dz, .9f);
        float top = o.y + ht*powf(sqrtf(1 - q), 1.0f - .55f*stnRock[0].flat) - .02f;
        float th = SHL_TURN;
        StnFrond(b, Vector3{ w.x, top, w.y }, .22f, 1.9f + th, .07f, .048f, 1);
        StnFrond(b, Vector3{ w.x + .03f, top, w.y }, .19f, 1.2f + th, -.07f, .042f, 2);
        StnFrond(b, Vector3{ w.x - .02f, top, w.y + .02f }, .14f, 2.6f + th, .05f, .036f, 3);
    }
    // a mat of green algae on the sea floor, lower left of the zoom: lots of small flat olive tufts
    for (int i = 0; i < (int)(70*STN_PEBBLES); i++) {
        float r = sqrtf(Hash(i, 861)), a = Hash(i, 862)*2*PI;
        float u = 833 + cosf(a)*r*28, v = 630 + sinf(a)*r*14;
        if (StnCovered(u, v, .95f)) continue;
        Vector3 o = StnSpot(u, v); float s = .045f + .05f*Hash(i, 863);
        Color c1 = Mix(Color{88,104,44,255}, Color{120,132,58,255}, Hash(i, 864)), c2 = Mix(Color{112,126,56,255}, Color{150,156,80,255}, Hash(i, 865));
        StnMini(b, Vector3{ o.x, o.y + s*.32f, o.z }, s, c1, c2, 60 + i, 1.1f);
    }
    // loose pebbles lying around the big stones (never on the black boulder)
    for (int i = 0; i < (int)(26*STN_PEBBLES); i++) {
        float u = Lerp(805, 1040, Hash(i, 821)), v = Lerp(542, 666, Hash(i, 822));
        if (StnCovered(u, v, 1.1f) || (u > 1042 && v < 615)) continue;
        Vector3 o = StnSpot(u, v); float s = (.02f + .05f*powf(Hash(i, 823), 2.0f))*STN_SIZE;
        Color c1 = { 116, 108, 94, 255 }, c2 = { 152, 142, 122, 255 };
        if (Hash(i, 824) < .30f) { c1 = Color{ 100, 78, 66, 255 }; c2 = Color{ 132, 100, 84, 255 }; }
        if (Hash(i, 825) < .20f) { c1 = Color{ 66, 62, 58, 255 }; c2 = Color{ 100, 94, 86, 255 }; }
        StnMini(b, Vector3{ o.x, o.y + s*.22f, o.z }, s, c1, c2, 100 + i, 1.0f);
    }
}
// =================== end SHALLOW-WATER STONES ===================

// ---------- water mesh: each water point knows its depth, its distance from the beach, which way the beach is, and a smoothed depth ----------
// REPLACES both WaterShore() and Terrain() (delete your old versions of both first).
// Positive "distance from the beach" means out in the sea. The raw polygon distance has kinks, so it is averaged over a few points
// around each spot: wave crests then curve smoothly round the bay instead of bending at every corner of the outline.
static float WaterShore(float x, float z) {
    float R = 1.2f + .04f*fminf(-z, 200.0f);
    float s = -Sdf(land, Vector2{ x, z });
    for (int ring = 1; ring <= 2; ring++)
        for (int i = 0; i < 8; i++) {
            float a = i*2*PI/8 + ring*.4f;
            s += -Sdf(land, Vector2{ x + cosf(a)*R*ring, z + sinf(a)*R*ring });
        }
    return s/17.0f;
}

static void Terrain(Builder &land3d, Builder &water) {
    { // the land, exactly as before
        const int NU = 300, NV = 260;
        vector<Vector3> p((NU+1)*(NV+1)); vector<Color> c(p.size());
        for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
            Vector2 g = W(-500 + i*2344.0f/NU, 184 + powf((float)j/NV, 1.6f)*900);
            int k = j*(NU+1) + i;
            p[k] = { g.x, Ground(g.x, g.y, &c[k]), g.y };
        }
        for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) {
            int k = j*(NU+1) + i, q[6] = {k, k+NU+1, k+1, k+1, k+NU+1, k+NU+2};
            land3d.Tri(p[q[0]], p[q[1]], p[q[2]], c[q[0]]);
            land3d.Tri(p[q[3]], p[q[4]], p[q[5]], c[q[3]]);
        }
    }
    { // the water
        const int NU = 300, NV = 260;
        vector<Vector3> p((NU+1)*(NV+1)); vector<float> sh(p.size());
        for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
            Vector2 g = W(-500 + i*2344.0f/NU, 184 + powf((float)j/NV, 1.6f)*900);
            int k = j*(NU+1) + i;
            p[k] = { g.x, Ground(g.x, g.y, 0), g.y };
            sh[k] = WaterShore(g.x, g.y);
        }
        // a smooth copy of the depth (no sand ripples) for the waves' shape: a 9-tap blur along the grid, both ways.
        // Leaning a wave forward multiplies every tiny wobble in its height, so the waves must not see the ripples.
        vector<float> dsm(p.size()), tmp(p.size());
        for (size_t k = 0; k < p.size(); k++) dsm[k] = -p[k].y;
        static const float bw[9] = { 1, 8, 28, 56, 70, 56, 28, 8, 1 };
        for (int pass = 0; pass < 2; pass++) {
            for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
                float a = 0;
                for (int d = -4; d <= 4; d++) {
                    int ii = pass == 0 ? (i + d < 0 ? 0 : (i + d > NU ? NU : i + d)) : i;
                    int jj = pass == 1 ? (j + d < 0 ? 0 : (j + d > NV ? NV : j + d)) : j;
                    a += bw[d + 4]*dsm[jj*(NU+1) + ii];
                }
                tmp[j*(NU+1) + i] = a/256.0f;
            }
            dsm = tmp;
        }
        // which way is the beach: the slope of the distance-from-the-beach, worked out from neighbouring grid points
        vector<Color> gc(p.size());
        for (int j = 0; j <= NV; j++) for (int i = 0; i <= NU; i++) {
            int i0 = i > 0 ? i - 1 : 0, i1 = i < NU ? i + 1 : NU, j0 = j > 0 ? j - 1 : 0, j1 = j < NV ? j + 1 : NV;
            int a0 = j*(NU+1) + i0, a1 = j*(NU+1) + i1, b0 = j0*(NU+1) + i, b1 = j1*(NU+1) + i;
            float ax = p[a1].x - p[a0].x, az = p[a1].z - p[a0].z, sa = sh[a1] - sh[a0];
            float bx = p[b1].x - p[b0].x, bz = p[b1].z - p[b0].z, sb = sh[b1] - sh[b0];
            float det = ax*bz - az*bx, gx = 1, gz = 0;
            if (fabsf(det) > 1e-4f*sqrtf((ax*ax + az*az)*(bx*bx + bz*bz))) { gx = (sa*bz - az*sb)/det; gz = (ax*sb - sa*bx)/det; }
            float gl = sqrtf(gx*gx + gz*gz);
            if (gl > 1e-5f) { gx /= gl; gz /= gl; } else { gx = 1; gz = 0; }
            gc[j*(NU+1) + i] = { (unsigned char)((gx*.5f + .5f)*255 + .5f), (unsigned char)((gz*.5f + .5f)*255 + .5f),
                                 (unsigned char)(Clamp(dsm[j*(NU+1) + i], 0.0f, 2.55f)*100.0f + .5f), 255 };
        }
        for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) {
            int k = j*(NU+1) + i, q[6] = {k, k+NU+1, k+1, k+1, k+NU+1, k+NU+2};
            // uv.x = depth, uv.y = distance from the beach, colour.rg = direction away from the beach, colour.b = smoothed depth
            for (int n : q) water.Vert({p[n].x, 0, p[n].z}, gc[n], -p[n].y, sh[n]);
        }
    }
}
// ---------- end water mesh ----------


static void FarCliff() {
    auto P = [](float u, float v) { float d = 900; return Vector3{ (u-672)*d/811, 5-(v-180)*d/811, -d }; };
    Vector2 k[] = { {270,182},{310,162},{430,160},{465,165},{560,163},{600,168},{670,169},{705,185},{820,196},{1000,202} };
    for (int i = 0; i < 9; i++)
        for (float u = k[i].x; u < k[i+1].x; u += 2) {
            float u2 = fminf(u+2, k[i+1].x);
            auto top = [&](float x) {
                float sum = 0;
                for (int o = -2; o <= 2; o++) {
                   float q = Clamp(x + o*6, k[0].x, k[9].x);
                   int j = 0;
                   while (j < 8 && q > k[j+1].x) j++;
                   sum += Lerp(k[j].y, k[j+1].y, (q-k[j].x)/(k[j+1].x-k[j].x));
                }
                return sum/5;
            };
            Color c = {125,152,190,130};
            DrawTriangle3D(P(u,183), P(u2,183), P(u2,top(u2)), c);
            DrawTriangle3D(P(u,183), P(u2,top(u2)), P(u,top(u)), c);
        }
    // mist: {u, v, half width, half height}
    float m[][4] = { {610,182,90,4}, {520,182,110,4}, {360,182,90,4} };
    float z = -898;
    for (auto &q : m) for (int r = 4; r > 0; r--) {
        z += .05f;
        auto E = [&](float t, float s) {
            Vector3 p = P(q[0]+cosf(t)*q[2]*s, q[1]+sinf(t)*q[3]*s);
            p.z = z;
            return p;
        };
        for (int i = 0; i < 20; i++)
            DrawTriangle3D(E(0,0), E((i+1)*PI/10, r/4.0f), E(i*PI/10, r/4.0f), {205,222,240,55});
    }
    float w[][5] = { {835,179,40,3.5f,45}, {790,176,30,2.5f,35}, {725,175,45,2,28},
                     {610,173,55,2,20}, {470,171,40,1.8f,16} };
    // drifting mist: small puffs that stretch, merge and pull apart
    float t = (float)GetTime();
    float wz = -896;
    for (int n = 0; n < 16; n++) {
        float along = n/15.0f;                        // 0 = on the cliff, 1 = past the end
        float nx = Noise(n*3.7f, t*.14f) - .5f;
        float ny = Noise(n*5.3f + 20, t*.18f) - .5f;
        float nw = Noise(n*2.1f + 40, t*.22f);
        float u = Lerp(450, 665, along) + nx*55;
        float v = Lerp(170, 176.5f, along) + ny*5;
        float wide = 9 + 30*nw, tall = 1 + 3*(1 - nw);   // stretching makes it thinner
        float strength = (4 + 18*along) * (.4f + 1.2f*Noise(n*7.9f, t*.25f));
        for (int r = 3; r > 0; r--) {
            wz += .01f;
            auto E = [&](float a, float s) {
                float rag = .3f + 1.4f*Noise(cosf(a)*1.7f + n*9 + t*.25f, sinf(a)*1.7f - t*.18f);
                Vector3 p = P(u + cosf(a)*wide*s*rag, v + sinf(a)*tall*s*rag);
                p.z = wz;
                return p;
            };
            Color fog = {210,226,242,(unsigned char)strength};
            for (int i = 0; i < 20; i++)
                DrawTriangle3D(E(0,0), E((i+1)*PI/10, r/3.0f), E(i*PI/10, r/3.0f), fog);
        }
    }
}

static const char *MID_VS = R"(#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord; uniform mat4 mvp;
out vec3 p; out float shade; out float fr;
float hs(vec2 q){ return fract(sin(dot(q,vec2(127.1,311.7)))*43758.5); }
float ns(vec2 q){ vec2 i=floor(q), f=fract(q); f=f*f*(3.0-2.0*f);
  return mix(mix(hs(i),hs(i+vec2(1,0)),f.x), mix(hs(i+vec2(0,1)),hs(i+1.0),f.x), f.y); }
void main(){
  p = vertexPosition; shade = 1.0; float h = vertexTexCoord.x;
  fr = -vertexTexCoord.x;   // height on the cliff, 0 = base, 1 = top (rocks = 0)
  if (h > 0.0) {                                    // h = 0 marks loose rocks
    float k = clamp(p.y/(28.0*min(h,1.0)+0.01), 0.2, 1.0), f = min(h,1.0), x = p.x;
    float wx = x + ns(vec2(x*0.09, f*4.0))*9.0;
    float out1 = pow(1.0-abs(ns(vec2(wx*0.045,1.0))*2.0-1.0), 3.0)*48.0;   // big outcrops
    float out2 = pow(ns(vec2(wx*0.14, f*2.0)), 2.0)*11.0;                   // small ones
    float layer = floor(f*5.0 + ns(vec2(x*0.03,7.0))*1.6);
    float ledge = (5.0-layer)*2.6 + hs(vec2(floor(wx*0.11+layer*0.37), layer))*5.0;
    float foot = pow(1.0-f, 2.0)*16.0;
    p.z += ((out1+out2)*(1.0-0.55*f*f) + ledge + foot)*k;
    float t = fract(x/82.0 + ns(vec2(x*0.015,3.0))*0.6);                   // big buttresses
    p.z += smoothstep(0.0,0.7,t)*(1.0-smoothstep(0.7,0.86,t))*42.0*k*(1.0-0.4*f*f);
    shade = mix(0.5, 1.2, smoothstep(0.0, 0.65, t));        // dark gap, bright front
    p.z -= max(h-1.0, 0.0)*900.0; // top runs ~157 units back
    p.y += (ns(vec2(x*0.12, p.z*0.1))-0.5)*3.5*f*k;
  }
  gl_Position = mvp*vec4(p, 1.0);
})";
 
static const char *MID_FS = R"(#version 330
in vec3 p; out vec4 o;
float hs(vec2 q){ return fract(sin(dot(q,vec2(127.1,311.7)))*43758.5); }
float ns(vec2 q){ vec2 i=floor(q), f=fract(q); f=f*f*(3.0-2.0*f);
  return mix(mix(hs(i),hs(i+vec2(1,0)),f.x), mix(hs(i+vec2(0,1)),hs(i+1.0),f.x), f.y); }
void main(){
  vec3 n = normalize(cross(dFdx(p), dFdy(p)));
  if (dot(n, vec3(0,5,0)-p) < 0.0) n = -n;
  float y = p.y + ns(vec2(p.x*0.04,2.0))*5.0 + ns(vec2(p.x*0.2,9.0));
  vec3 c = mix(vec3(0.55,0.31,0.21), vec3(0.73,0.50,0.33), ns(vec2(y*0.42, p.x*0.006)));
  c = mix(c, vec3(0.74,0.40,0.24), 0.75*smoothstep(0.42,0.68, fbm(vec2(p.x*0.035+p.z*0.03, p.y*0.035))));      // red-orange patches
  c = mix(c, vec3(0.80,0.66,0.48), 0.6*smoothstep(0.52,0.72, fbm(vec2(p.x*0.05+30.0, p.y*0.05+p.z*0.02))));    // pale buff patches
  float big = fbm(vec2(p.x*0.02+5.0, p.y*0.03+p.z*0.01));                       // large color zones
  c = mix(c, c*vec3(1.2,0.8,0.65), smoothstep(0.55,0.72,big));                    // deep red zones
  c = mix(c, vec3(0.62,0.58,0.52)*(0.8+0.4*fbm(p.xy*0.1)), 0.75*(1.0-smoothstep(0.28,0.42,big))); // grey-buff zones
  c *= mix(0.5, 1.05, smoothstep(3.0,18.0, p.y + fbm(vec2(p.x*0.06,3.0))*6.0));   // shadowed lower face
  c = mix(c, vec3(0.40,0.27,0.21), smoothstep(0.55,0.75, ns(vec2(p.x*0.06, y*0.15))));
  c *= 1.0 - 0.3*smoothstep(0.68,0.85, ns(vec2(y*1.7, p.x*0.02)));                  // bedding cracks
  c *= 1.0 - 0.3*smoothstep(0.6,0.85, ns(vec2(p.x*0.45, y*0.07)));                  // vertical joints
  c *= 0.82 + 0.36*ns(vec2(p.x*0.7+p.z*0.3, y*0.9));                                // grain
  c = mix(c, vec3(0.23,0.19,0.17), 1.0-smoothstep(3.0,7.0, p.y + ns(vec2(p.x*0.15,4.0))*4.0));
  float light = 0.42 + 0.78*max(dot(n, normalize(vec3(0.7,0.6,0.35))), 0.0);
  o = vec4(mix(c*light, vec3(0.64,0.74,0.85), 0.18), 1.0);                          // haze
})";
 
static const char *MID_FS2 = R"(#version 330
in vec3 p; in float shade; in float fr; out vec4 o;
float hs(vec2 q){ return fract(sin(dot(q,vec2(127.1,311.7)))*43758.5); }
float ns(vec2 q){ vec2 i=floor(q), f=fract(q); f=f*f*(3.0-2.0*f);
  return mix(mix(hs(i),hs(i+vec2(1,0)),f.x), mix(hs(i+vec2(0,1)),hs(i+1.0),f.x), f.y); }
float fbm(vec2 q){ return 0.55*ns(q) + 0.28*ns(q*2.3) + 0.17*ns(q*5.1); }
float rough(vec3 q){
  float y = q.y + fbm(vec2(q.x*0.05, 1.0))*4.0;
  return fbm(vec2(q.x*0.05, y*0.05))*2.2 + fbm(vec2((q.x+q.z)*0.22, y*0.22))*1.6
       + fbm(vec2((q.x+q.z)*0.45, y*0.45))*0.7;
}
// one natural patch: centre (cx along the cliff, cf height 0..1), size, colour, strength
vec3 spot(vec3 c, float f, float cl, float cx, float cf, float rx, float rf, vec3 col, float s){
  float d = length(vec2((p.x-cx)/rx, (f-cf)/rf)) + (fbm(vec2(p.x*0.3+cx, f*8.0))-0.5)*1.2; // irregular edge
  float brk = smoothstep(0.3, 0.6, fbm(vec2(p.x*0.5+cx, f*10.0)));                       // broken up inside
  return mix(c, col, s*(1.0-smoothstep(0.5,1.0,d))*(0.45+0.55*brk)*cl);
}
void main(){
  vec3 n = normalize(cross(dFdx(p), dFdy(p)));
  float upward = n.y;
  float r = rough(p);
  vec3 g = vec3(rough(p+vec3(0.6,0,0))-r, rough(p+vec3(0,0.6,0))-r, 0.0)/0.6;
  n = normalize(n - g*0.25);
  n = normalize(n*vec3(0.35,1.0,1.0));                           // no dark bars at wall corners
  float f = clamp(fr, 0.0, 1.0);
  float cl = step(0.0005, fr);                                   // 1 = cliff, 0 = loose rocks
  float xs = p.x + (fbm(vec2(p.y*0.08, p.x*0.01))-0.5)*8.0;
  vec3 c = vec3(0.43,0.31,0.22);                                 // left: warm tan
  c = mix(c, vec3(0.38,0.27,0.19), smoothstep(-205.0,-185.0, xs)); // middle: brown
  c = mix(c, vec3(0.30,0.26,0.24), smoothstep(-150.0,-125.0, xs)); // right end: grey-brown

  // light patches, low on the cliff just above the rocks (like the photo)
  c = spot(c, f, cl, -170.0, 0.31, 20.0, 0.13, vec3(0.74,0.60,0.49), 1.0);  // main pale patch
  c = spot(c, f, cl, -218.0, 0.30,  9.0, 0.12, vec3(0.70,0.57,0.46), 0.9);  // left pale patch
  c = spot(c, f, cl, -132.0, 0.32, 12.0, 0.11, vec3(0.62,0.50,0.40), 0.8);  // faint right patch
  c = spot(c, f, cl, -195.0, 0.42,  6.0, 0.09, vec3(0.66,0.53,0.43), 0.6);  // small spot
  c = spot(c, f, cl, -240.0, 0.62, 14.0, 0.10, vec3(0.50,0.38,0.29), 0.35); // slight upper-left lightening
  c = spot(c, f, cl, -150.0, 0.55, 12.0, 0.12, vec3(0.27,0.18,0.13), 0.55); // dark recess

  // --- details (short and broken, never full-length lines) ---
  float ck = abs(fbm(vec2(p.x*0.9 + fbm(vec2(p.x*0.05,p.y*0.2))*3.0, p.y*0.12)) - 0.5);
  float crack = (1.0-smoothstep(0.0,0.03,ck))*smoothstep(0.55,0.7,fbm(vec2(p.x*0.2,p.y*0.25)));
  c *= 1.0 - 0.4*crack*smoothstep(0.6,0.72,fbm(vec2(p.x*0.15+3.0,p.y*0.2)))*cl;       // cracks                                                            // small overhang shadows
  c *= 1.0 - 0.15*smoothstep(0.72,0.8, ns(vec2(p.x*2.2+p.z*1.5, p.y*2.2)))*cl;       // pitting
  c = mix(c, c*1.25, 0.6*smoothstep(0.75,0.82, ns(vec2(p.x*1.7+40.0, p.y*1.7)))*cl); // light flecks
  c *= 1.0 - 0.18*smoothstep(0.62,0.72, ns(vec2(p.x*0.8,1.0)))
              *smoothstep(0.55,0.7, fbm(vec2(p.x*0.3,p.y*0.06)))*cl;               // short drip stains

  float low = 1.0 - smoothstep(0.0, 7.0, p.y + (fbm(vec2(p.x*0.06, p.y*0.15))-0.5)*5.0);   // fades in gradually, no edge
  low *= low;
  float endPlat = (1.0 - smoothstep(1.5, 3.0, p.y + (fbm(vec2(p.x*0.2,8.0))-0.5)*1.5))
                * smoothstep(-125.0, -105.0, p.x);                                          // low platform at the end
  c = mix(c, vec3(0.30,0.29,0.28), max(low*0.7, endPlat)*cl + (1.0-cl));                  // grey near the base + rocks
  c = mix(c, vec3(0.47,0.45,0.42), smoothstep(0.6,0.9,upward)*step(0.95,f)); // real top only
  c *= (0.9 + 0.2*fbm(vec2(p.x*0.3+p.z*0.2, p.y*0.3)))*(0.94 + 0.12*fbm(p.xy*1.1)); // grain
  float sun = max(dot(n, normalize(vec3(0.55,0.55,0.65))), 0.0);
  vec3 lit = c*(vec3(0.38,0.42,0.50) + vec3(0.95,0.85,0.70)*sun);
  lit *= shade;
  o = vec4(mix(lit, vec3(0.64,0.73,0.84), 0.2), 1.0);
})";

static const int MID_K = 20;   // points in each cross-section

static float MidNoise(float x, int seed) {          // smooth 1D noise, 0..1
    float fx = floorf(x); int i = (int)fx + 100000;
    float t = x - fx; t = t*t*(3 - 2*t);
    return Lerp(Hash(i, seed), Hash(i + 1, seed), t);
}
static float MidStep(float v, float a, float b) {   // smoothstep
    float t = fminf(fmaxf((v - a)/(b - a), 0.0f), 1.0f);
    return t*t*(3 - 2*t);
}
static float MidTopY(const Vector2 *top, int n, float x) { // height of your traced edge at x
    if (x <= top[0].x) return top[0].y;
    for (int i = 0; i < n - 1; i++)
        if (x <= top[i+1].x)
            return Lerp(top[i].y, top[i+1].y, (x - top[i].x)/(top[i+1].x - top[i].x));
    return top[n-1].y;
}

static float MidFacet(float x, float seg, int seed) { // straight lines between random points, -1..1
    float u = x/seg + 1000; int i = (int)floorf(u); float t = u - floorf(u);
    return Lerp(Hash(i, seed), Hash(i + 1, seed), t)*2 - 1;
}

static void MidSection(const Vector2 *top, int n, float x, float d, float tall, Vector3 *out) {
    float H = fmaxf(MidTopY(top, n, x), .5f)*tall;
    float along = (x - top[0].x)/(top[n-1].x - top[0].x);           // 0 = left end, 1 = tip
    H *= 1 + .05f*(MidNoise(x*.15f, 20) - .5f);                     // slightly ragged top edge

    // END: the headland turns away from you and gets narrower, instead of a ramp with a flat cut end
    float e = MidStep(along, .72f, 1.0f);
    float front = -d + MidFacet(x, 12.0f, 21)*5 - 45*e*e;           // face curves back near the tip
    float deep = 1 - .5f*e;                                         // top runs less far back near the tip

    // jut-outs (unchanged, but none at the very end)
    float ju = x/18 + 1000, jt = ju - floorf(ju);
    float j = (Hash((int)floorf(ju), 23) > .7f) * MidStep(jt, 0, .3f) * (1 - MidStep(jt, .7f, 1)) * (1 - e);
    float sh = Hash((int)floorf(ju), 32);
    float P  = 4 + j*(22 + 22*sh);

    // BOTTOM: uneven rubble slope instead of one continuous ledge line
    float tw = (3 + 6*MidNoise(x*.09f, 33))*fminf(H/10, 1);        // slope width, shrinks where the cliff is low
    float th = .02f + .05f*MidNoise(x*.13f, 34);
    float hs = Lerp(th + .01f, (.16f + .14f*sh)*(1 + .5f*(MidNoise(x*.35f, 37) - .5f) + .25f*(MidNoise(x*1.1f, 38) - .5f)), j); // uneven ledge tops
    
    float a = .45f + .05f*(MidNoise(x*.05f, 26) - .5f);
    float b = .62f + .05f*(MidNoise(x*.05f, 27) - .5f);
    float c = .76f + .04f*(MidNoise(x*.05f, 28) - .5f);
    float sec[MID_K][2] = {                          // {distance back from base line, fraction of H}
        {-P-tw, 0}, {-P-tw*.4f, th*.5f}, {-P, th},              // rubble slope at the foot
        {-P+.6f, hs}, {-P+1.5f, hs+.03f*j}, {-1, hs+.12f*j},    // jut-out shelf: top slopes up toward the cliff
        {0, hs+.14f*j+.03f},                                    // main face
        {.4f, a}, {1.8f, a+.01f},
        {2.2f, b}, {3.6f, b+.01f},
        {4.0f, c}, {4.6f, .96f}, {5.4f, 1},
        {20, 1.01f}, {38, 1.02f},
        {100, 1}, {140, .93f}, {150, .5f}, {155, 0} };
    for (int k = 0; k < MID_K; k++) {
        float back = sec[k][0] > 5.4f ? 5.4f + (sec[k][0] - 5.4f)*deep : sec[k][0];
        // end drop: the back drops a little before the front, and the edge is ragged -> rounded, rocky end
        float ak = along + .18f*sqrtf(fminf(fmaxf(sec[k][0], 0.0f)/155, 1)) + .05f*(MidNoise(x*.2f + k*.37f, 35) - .5f);
        float drop = 1 - .45f*MidStep(ak, .80f, .83f) - .42f*MidStep(ak, .90f, .935f);   // two uneven step-downs
        float plat = 1.5f + 1.5f*MidNoise(x*.3f + k*.5f, 36);       // low rocky platform the end steps down to
        out[k] = { x, sec[k][1]*fmaxf(H*drop, plat), front - back };
    }
}

static void MidTri(Builder &b, Vector3 a, Vector3 c, Vector3 e) { // both windings, so culling can't hide it
    b.Vert(a, WHITE, 0); b.Vert(c, WHITE, 0); b.Vert(e, WHITE, 0);
    b.Vert(a, WHITE, 0); b.Vert(e, WHITE, 0); b.Vert(c, WHITE, 0);
} 

static void MidTriF(Builder &b, Vector3 a, float fa, Vector3 c, float fc, Vector3 e, float fe) { // passes height fraction
    b.Vert(a, WHITE, -fa); b.Vert(c, WHITE, -fc); b.Vert(e, WHITE, -fe);
    b.Vert(a, WHITE, -fa); b.Vert(e, WHITE, -fe); b.Vert(c, WHITE, -fc);
}
 
static void MidCliff() {
    static Model m; static bool built = false;
    if (!built) {
        built = true;
        const float d = 300;
        const float TALL = 1.15f; // trace measured from the horizon, not the cliff base. 1.0 = your old height
        // top edge traced from the photo: {across, height}
        Vector2 top[] = { {180,153},{285,153},{318,154},{346,157},{379,159},{407,156},{421,159},{448,160},{474,158},
            {514,162},{534,163},{551,167},{560,175},{567,176},{582,181},{590,180},{605,183},{620,190} };
        for (auto &t : top) t = { (480 + (t.x-610)*1.3f - 672)*d/811, 5 + (180-t.y)*2*d/811 };
        Builder b;
        int ncols = (int)((top[17].x - top[0].x)/1.5f);
        Vector3 prev[MID_K], cur[MID_K];
        float pf[MID_K], cf[MID_K];   // height fraction of each point: 0 = base, 1 = top
        for (int c = 0; c <= ncols; c++) {
            float x = Lerp(top[0].x, top[17].x, (float)c/ncols);
            MidSection(top, 18, x, d, TALL, cur);
            float Ht = 8.0f;
            for (int k = 0; k < MID_K; k++) Ht = fmaxf(Ht, cur[k].y);
            for (int k = 0; k < MID_K; k++) cf[k] = fminf(cur[k].y/Ht, 1.0f) + .001f;
            if (c > 0)
                for (int k = 0; k < MID_K - 1; k++) {
                    MidTriF(b, prev[k], pf[k], cur[k], cf[k], cur[k+1], cf[k+1]);
                    MidTriF(b, prev[k], pf[k], cur[k+1], cf[k+1], prev[k+1], pf[k+1]);
                }
            if (c == 0 || c == ncols) // close both ends
                for (int k = 0; k < MID_K - 2; k++) MidTriF(b, cur[MID_K-1], cf[MID_K-1], cur[k], cf[k], cur[k+1], cf[k+1]);
            for (int k = 0; k < MID_K; k++) { prev[k] = cur[k]; pf[k] = cf[k]; }
        }
        // rocks: mixed sizes, mostly piled near the foot, a few further out (no continuous row)
        for (int i = 0; i < 65; i++) {
            float x = Lerp(top[2].x, top[17].x + 28, Hash(i,11)), s = 1.5f + 4.5f*powf(Hash(i,12), 2);
            bool tip = x > top[14].x; // rocks out in the water
            float z = -d + 6 + 30*powf(Hash(i,13), 1.3f);
            b.Blob({x, s*.25f, z}, {s*1.3f, tip ? s*.45f : s*.7f, s}, WHITE, .6f, Hash(i,14)*6, 10, 7);
        }
        m = b.Upload();
        m.materials[0].shader = LoadShaderFromMemory(MID_VS, MID_FS2);
    }
    rlDisableBackfaceCulling();          // cliff rocks are wound inward; draw both sides
    DrawModel(m, {0,0,0}, 1, WHITE);
    rlEnableBackfaceCulling();
}

static const char *NEAR_VS = R"(#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord; uniform mat4 mvp;
out vec3 p; out float layer;
void main(){ p = vertexPosition; layer = vertexTexCoord.x; gl_Position = mvp*vec4(p,1.0); })";

static const char *NEAR_FS = R"(#version 330
in vec3 p; in float layer; out vec4 o;
float hs(vec2 q){ return fract(sin(dot(q,vec2(127.1,311.7)))*43758.5); }
float ns(vec2 q){ vec2 i=floor(q), f=fract(q); f=f*f*(3.0-2.0*f);
  return mix(mix(hs(i),hs(i+vec2(1,0)),f.x), mix(hs(i+vec2(0,1)),hs(i+1.0),f.x), f.y); }
float fbm(vec2 q){ return 0.55*ns(q) + 0.28*ns(q*2.3) + 0.17*ns(q*5.1); }
void main(){
  vec3 n = normalize(cross(dFdx(p), dFdy(p)));
  if (dot(n, vec3(0,5,0)-p) < 0.0) n = -n;
  float up = n.y, cl = step(0.5, layer);                     // cl: 1 = cliff, 0 = loose rocks
  float w = p.x + p.z*0.6;
  float topf = smoothstep(0.3, 0.65, up)*cl;                 // upward-facing rock (the hill)
  n = normalize(mix(n, vec3(0,1,0), 0.7*topf));              // soften facets on the hill so triangles don't show
  // sandstone palette from the photo: ochre / orange-tan, browns, pale buff
  vec3 c = vec3(0.70,0.50,0.34);                                                                   // ochre tan
  c = mix(c, vec3(0.56,0.37,0.25), smoothstep(0.42,0.62, fbm(vec2(w*0.045+3.0, p.y*0.05))));       // brown areas
  c = mix(c, vec3(0.80,0.54,0.33), 0.6*smoothstep(0.55,0.72, fbm(vec2(w*0.07+50.0, p.y*0.06))));   // orange areas
  c = mix(c, vec3(0.86,0.73,0.58), 0.7*smoothstep(0.58,0.74, fbm(vec2(w*0.09+31.0, p.y*0.09))));   // pale buff patches
  c = mix(c, vec3(0.42,0.29,0.20), 0.5*smoothstep(0.62,0.78, fbm(vec2(w*0.08+70.0, p.y*0.1))));    // umber patches
  c *= 0.94 + 0.12*hs(vec2(floor(max(layer - 1.0, 0.0)), 7.0));                                   // layers nudge brightness
  // weathered grey-tan on top (greyer up there in the photo)
  // small light patches (like the mid cliff), scattered, mostly on the lower and middle face
  float spot = smoothstep(0.55, 0.62, fbm(vec2(w*0.28+90.0, p.y*0.32 + p.z*0.1)))
             *(0.45 + 0.55*smoothstep(0.35, 0.6, fbm(vec2(w*0.6+3.0, p.y*0.6))));
  float where = mix(0.35, 1.0, 1.0 - smoothstep(0.5, 1.0, (p.y - 1.0)/14.0));
  c = mix(c, vec3(0.90,0.80,0.68), 0.95*spot*where);
  c = mix(c, vec3(0.80,0.72,0.62), 0.6*smoothstep(0.62, 0.7, fbm(vec2(w*0.35+40.0, p.z*0.35)))*topf);   // same light patches on top
  c = mix(c, vec3(0.62,0.55,0.46)*(0.85 + 0.3*fbm(vec2(w*0.3, p.z*0.3))), 0.75*topf);
  // gritty, pitted sandstone texture
  float g = ns(vec2(w*5.3, p.y*5.3))*0.5 + ns(vec2(w*11.1+11.0, p.y*11.1))*0.3 + ns(vec2(w*23.7+23.0, p.y*23.7))*0.2;
  c *= 0.84 + 0.32*g;
  c *= 1.0 - 0.12*smoothstep(0.76,0.84, ns(vec2(w*7.1+5.0, p.y*7.1 + p.z*3.0)))*cl;               // pits
  // short broken cracks, short drip stains
  float ck = abs(fbm(vec2(w*0.9 + fbm(vec2(w*0.05, p.y*0.2))*3.0, p.y*0.12)) - 0.5);
  float crack = (1.0 - smoothstep(0.0,0.03,ck))*smoothstep(0.55,0.7, fbm(vec2(w*0.2,p.y*0.25)))
              *smoothstep(0.6,0.72, fbm(vec2(w*0.15+3.0,p.y*0.2)));
  c *= 1.0 - 0.4*crack*cl;
  c *= 1.0 - 0.15*smoothstep(0.62,0.72, ns(vec2(w*0.8,1.0)))*smoothstep(0.55,0.7, fbm(vec2(w*0.3,p.y*0.06)))*cl;
  // grey toward the foot, loose rocks grey-tan
  float low = 1.0 - smoothstep(0.0, 4.0, p.y + (fbm(vec2(w*0.08, p.y*0.2)) - 0.5)*3.0); low *= low;
  c = mix(c, vec3(0.52,0.46,0.40), low*0.5*cl + (1.0 - cl)*0.8);
  c *= 0.9 + 0.2*fbm(vec2(w*0.3, p.y*0.3));
  if (layer > 99.5) {                                   // the rock shelf (near cliff part 2)
    float id = floor(layer - 100.0 + 0.5);
    float wt = smoothstep(0.5, 0.8, abs(n.y));          // 0 on the sides, 1 on the top
    vec2 q = mix(vec2(p.x*0.7 + p.z*0.7, p.y), p.xz, wt); // sides use height, top uses ground position (no streaks)
    vec3 s = mix(vec3(0.70,0.45,0.29), vec3(0.45,0.34,0.27), hs(vec2(id, 3.0)));                    // each mass its own colour
    s = mix(s, vec3(0.80,0.62,0.45), 0.75*smoothstep(0.5,0.68, fbm(q*0.12 + vec2(id, 0.0))));      // pale orange patches
    s = mix(s, vec3(0.32,0.29,0.27), 0.85*smoothstep(0.45,0.62, fbm(q*0.09 + vec2(40.0, id))));    // dark grey patches
    s = mix(s, vec3(0.56,0.33,0.22), 0.5*smoothstep(0.5,0.7, fbm(q*0.25 + vec2(9.0, 0.0))));       // rust patches
    s = mix(s, vec3(0.27,0.25,0.24), 0.85*smoothstep(-40.0,-5.0, p.x + (fbm(vec2(p.z*0.1,7.0))-0.5)*12.0)); // darker toward the tip
    s = mix(s, vec3(0.20,0.18,0.17), 1.0 - smoothstep(0.2,1.4, p.y + (fbm(q*0.4)-0.5)*0.8));      // wet dark rock at the waterline
    float g2 = ns(q*5.3)*0.5 + ns(q*11.1 + vec2(11.0))*0.3 + ns(q*23.7 + vec2(23.0))*0.2;
    c = s*(0.82 + 0.36*g2)*(0.85 + 0.3*fbm(q*0.3));
  }
  // deep WARM shadows: undersides and hollows go dark brown
  float occ = mix(0.28, 1.0, smoothstep(-0.6, 0.1, up));
  float sun = max(dot(n, normalize(vec3(0.55,0.55,0.65))), 0.0);
  vec3 lit = c*(vec3(0.30,0.25,0.22) + vec3(1.05,0.92,0.75)*sun)*occ;
  o = vec4(mix(lit, vec3(0.66,0.75,0.86), 0.10), 1.0);
})";

// ---------- layer (strata) helpers ----------
static const int NEAR_NS = 40;            // number of layers
static float nearBed[NEAR_NS + 1];        // where each layer starts, before warping

static void NearStrataInit() {
    float y = -1;
    for (int L = 0; L <= NEAR_NS; L++) {
        nearBed[L] = y;
        float r = Hash(L, 901);
        if (r < .35f)      y += .2f + .3f*Hash(L, 902);   // thin beds
        else if (r < .85f) y += .5f + .7f*Hash(L, 902);   // medium
        else               y += 1.4f + 1.0f*Hash(L, 902); // a few thick beds
    }
}
// which layer a point is in: integer part = layer, fraction = how far up inside it
static float NearStrata(float x, float y) {
    float u = y - .05f*x                                    // gentle dip along the cliff
            + (Noise(x*.035f, 11) - .5f)*5.0f               // broad warping
            + (Noise(x*.13f, 12) - .5f)*1.0f;               // small waviness
    for (int L = 0; L < NEAR_NS; L++) {
        int L2 = L + 2 > NEAR_NS ? NEAR_NS : L + 2;
        float lo = nearBed[L]   + (Noise(x*.09f, 100 + L) - .5f)*.9f*(nearBed[L+1] - nearBed[L]);
        float hi = nearBed[L+1] + (Noise(x*.09f, 101 + L) - .5f)*.9f*(nearBed[L2] - nearBed[L+1]);
        if (u < hi) return L + fminf(fmaxf((u - lo)/fmaxf(hi - lo, .05f), 0), .999f);
    }
    return NEAR_NS - .001f;
}
// how far one bed sticks out at x: hard beds stand out, soft beds are eroded back
static float NearBedOut(float x, int k) {
    float hard = Hash(k, 903);
    float erode = Noise(x*.12f, 200 + k);                                   // erosion changes along the cliff
    if (hard > .5f) return  (.4f + 2.4f*(hard - .5f)*2)*(.3f + .9f*erode); // hard bed: ledge
    return -(.5f + 2.2f*(.5f - hard)*2)*(.4f + .9f*erode);                  // soft bed: notch
}
static float NearLayerDepth(float x, float sc) {
    int L = (int)sc; float f = sc - L;
    float a = NearBedOut(x, L);
    float b = NearBedOut(x, L + 1 < NEAR_NS ? L + 1 : L);
    float p = NearBedOut(x, L > 0 ? L - 1 : 0);
    float shape = a*(.75f + .25f*Smooth(0, .3f, f)) - (a > 0 ? .25f*a*(1 - Smooth(0, .25f, f)) : 0);
    float d = Lerp(Lerp(p, a, .5f), shape, Smooth(0, .15f, f));            // blend from the bed below
    return Lerp(d, Lerp(a, b, .5f), Smooth(.85f, 1, f));                   // and into the bed above
}

// ---------- the traced sections (filled in by NearSetup) ----------
static float nearX0[4], nearX1[4], nearDs[4], nearLX, nearRX, nearHL;

static void NearSetup() {
    const float SQUEEZE = .45f; // length: smaller = shorter
    const float BACK = 1.35f;   // distance: bigger = further back
    const float TALLN = 1.85f;  // height of the left end above the horizon: bigger = taller
    // traced from the photo: left edge u, right edge u, top v, distance away
    const float rock[4][4] = { {-150, 95, 107, 74}, { 75, 205, 130, 77},
                               {190, 268, 137, 72}, {252, 322, 152, 78} };
    for (int k = 0; k < 4; k++) {
        float left  = -150 + (rock[k][0] + 150)*SQUEEZE;
        float right = -150 + (rock[k][1] + 150)*SQUEEZE;
        float d = rock[k][3]*BACK;
        nearX0[k] = (left - 672)*d/811;
        nearX1[k] = (right - 672)*d/811;
        nearDs[k] = d;
    }
    nearHL = (180 - rock[0][2])*nearDs[0]/811*TALLN;    // left end height above eye level
    nearLX = nearX0[0]; nearRX = nearX1[3];
    for (int k = 0; k < 4; k++) { nearLX = fminf(nearLX, nearX0[k]); nearRX = fmaxf(nearRX, nearX1[k]); }
}
static float NearBlend(float x, const float *v) {   // smooth blend between the traced sections
    float s = 0, ws = 0;
    for (int k = 0; k < 4; k++) {
        float m = (nearX0[k] + nearX1[k])/2, h = (nearX1[k] - nearX0[k])/2 + 4;
        float w = fmaxf(0, 1 - fabsf(x - m)/h); w = w*w*(3 - 2*w) + 1e-4f;
        s += v[k]*w; ws += w;
    }
    return s/ws;
}

// ---------- vertical jut-outs: irregular columns ----------
// each column: random width, random depth, its own height, and some step back part way up
struct NearCol { float x0, w, depth, hmul, breakAt, stepBack, wall; };
static NearCol nearCols[64]; static int nearNC = 0;

static void NearColsInit(float LX, float RX, int seed) {
    nearNC = 0;
    float x = LX - 4, prevDepth = 5;
    while (x < RX + 4 && nearNC < 64) {
        NearCol c;
        int i = nearNC;
        float r = Hash(i, seed);
        c.w = 1.8f + 9.0f*r*r;                                         // mostly narrow, a few wide
        float d = 13*powf(Hash(i, seed + 1), 1.3f) + 3*(Noise(x*.06f, seed) - .5f);
        if (fabsf(d - prevDepth) < 2.5f) d = prevDepth + (d > prevDepth ? 2.5f : -2.5f)*(Hash(i, seed + 6) < .7f ? 1.0f : 0.3f);
        c.depth = fminf(fmaxf(d, 0), 15);
        c.hmul = .88f + .14f*Hash(i, seed + 2) + .04f*c.depth/15;         // columns that stick out are a bit taller
        c.breakAt = .3f + .5f*Hash(i, seed + 3);                         // height where this column steps back
        c.stepBack = Hash(i, seed + 4) < .45f ? 1.5f + 5*Hash(i, seed + 5) : 0;
        c.wall = .6f + 2.2f*Hash(i, seed + 7);                           // side walls: some sharp, some worn
        c.x0 = x;
        nearCols[nearNC++] = c;
        prevDepth = c.depth;
        x += c.w;
    }
}
static float NearColAt(int i, float yf, float *hmul) {   // depth of column i at height fraction yf
    if (i < 0) i = 0;
    if (i >= nearNC) i = nearNC - 1;
    const NearCol &c = nearCols[i];
    if (hmul) *hmul = c.hmul;
    return c.depth - c.stepBack*Smooth(c.breakAt - .1f, c.breakAt + .1f, yf);
}
static float NearJutY(float x, float yf, float *hmul) {   // column depth at (x, height fraction)
    int i = 0;
    while (i < nearNC - 1 && nearCols[i].x0 + nearCols[i].w < x) i++;
    const NearCol &c = nearCols[i];
    float hA, hP, hN;
    float dA = NearColAt(i, yf, &hA), dP = NearColAt(i - 1, yf, &hP), dN = NearColAt(i + 1, yf, &hN);
    float t = (x - c.x0)/c.w, side = fminf(c.wall/c.w, .45f);
    float d = dA, h = hA;
    if (t < side)     { float k = Smooth(0, side, t);     d = Lerp((dP + dA)/2, dA, k); h = Lerp((hP + hA)/2, hA, k); }
    if (t > 1 - side) { float k = Smooth(1 - side, 1, t); d = Lerp(dA, (dA + dN)/2, k); h = Lerp(hA, (hA + hN)/2, k); }
    d += sinf(t*PI)*(.4f + 1.2f*Hash(i, 77));                        // gentle bulge, different per column
    if (hmul) *hmul = h;
    return d + 1.2f*(Noise(x*.35f, 8) - .5f);
}

// height: slopes down toward the sea, but the end stays taller than the mid cliff
static float NearHeight(float x, float hmul) {
    const float ENDFRAC = .68f;                                      // right end height compared to the left end
    float t = Clamp((x - nearLX)/(nearRX - nearLX), 0, 1);
    float slope = Lerp(1.0f, ENDFRAC, powf(t, 1.2f));
    return 5 + nearHL*slope*hmul*(1 + .05f*(Noise(x*.3f, 3) - .5f));
}
static float NearFront(float x)  { return -NearBlend(x, nearDs); }

// 0 along most of the cliff, rising to 1 over the last 9 units: used to round off the far end (beside the mid cliff)
static float NearEndRound(float x) { float t = Smooth(nearRX - 9, nearRX, x); return t*t; }

// top of the cliff: the face ends at a low, broken lip and the rock surface climbs back to a lumpy crest
// (so from the beach you see the top surface sloping up away from you, like the photo)
static float NearTop(float x, float Hlip, float s) {      // s = distance back from the lip
    const float BACK = 40;                                 // how far back the hill runs before dropping away
    // the whole thing is a hill: a broad convex rise behind the edge, rounding over into the cliff face
    float rise = 2.4f + 1.4f*Noise(x*.05f, 21);            // how much higher the hilltop is than the edge
    rise *= 1 - .75f*NearEndRound(x);                      // the hill rolls down toward the far end
    float crestAt = 20 + 6*Noise(x*.04f, 22);              // how far back the hilltop is
    float u = fminf(s/crestAt, 1);
    float hill = 1 - (1 - u)*(1 - u);                      // convex: steepest at the edge, flattening on top
    // weathered edge: the first few units round over instead of meeting the face at a sharp corner
    float shoulder = -1.2f*(1 - Smooth(0, 4, s));
    // variation going up and back (not side to side): a few low benches at their own depths
    float benches = 0;
    for (int k = 0; k < 3; k++) {
        float at = (k + .4f + .5f*Noise(x*.04f, 40 + k))/3.4f;
        benches += (.25f + .4f*Hash(k, 41))*(Smooth(at - .04f, at + .04f, u) - u);   // step without adding height
    }
    float lumps = (Noise(x*.07f, s*.5f) - .5f)*.9f*Smooth(0, 3, s)
                + (Noise(x*.18f + 20, s*1.3f) - .5f)*.3f;
    float down = Smooth(crestAt + 6, BACK, s);             // far side of the hill drops away
    return Lerp(Hlip + rise*hill + shoulder + benches + lumps, -.3f, down);
}

static float NearTopBack() { return 40; }

// overhangs: big rounded rock masses that stick out, with deep eroded hollows under them (front face only)
static float NearOverhang(float x, float yf) {           // x along the cliff, yf = 0 bottom .. 1 top
    float out = 0;
    for (int k = 0; k < 2; k++) {                        // 2 tiers of overhang at different heights
        float lip   = .32f + .3f*k + .07f*(Noise(x*.05f, 300 + k) - .5f);        // height of the overhang's underside (wanders slowly)
        float thick = .16f + .1f*Noise(x*.06f, 310 + k);                          // how tall the overhanging mass is
        float on    = Smooth(.3f, .55f, Noise(x*.04f + k*7, 320 + k));           // only along some stretches of the cliff
        float reach = (2.5f + 3.0f*Noise(x*.07f, 330 + k))*on;                     // how far the mass sticks out
        // the mass above the underside: rounded, bulging most in its middle
        float v = fminf(fmaxf((yf - lip)/thick, 0), 1);
        float mass = (yf > lip ? sinf(v*PI*.5f + .25f*PI) : 0)*(1 - Smooth(lip + thick*.5f, lip + thick + .12f, yf));
        // the hollow under it: tall, eroded back, deepest right under the overhang, curving out at the bottom
        float hollowH = .13f + .09f*Noise(x*.08f, 340 + k);
        float hv = fminf(fmaxf((lip - yf)/hollowH, 0), 1);                         // 0 at the underside, 1 at the hollow's floor
        float hollow = (yf <= lip ? (1 - hv*hv) : 0)*(2.5f + 2.5f*Noise(x*.1f, 350 + k))*on;
        out += reach*mass - hollow;
    }
    // lumpy, rounded surface on the masses (big knobs, not fine noise)
    out += (Noise(x*.22f, yf*5) - .5f)*1.1f + (Noise(x*.55f + 9, yf*11) - .5f)*.35f;
    return out*(1 - Smooth(.86f, .97f, yf))*Smooth(.02f, .12f, yf);   // leave the lip at the top and the foot alone
}

// how far back the cliff's far end is cut at height y: each layer ends at its own place (hard beds stick out,
// soft beds are eroded in), and the whole end leans back toward the top
static float NearEndCut(float y, float Hend) {
    float sc = NearStrata(nearRX, y);
    int L = (int)sc; float f = sc - L;
    float a = (1 - Hash(L, 903))*3.5f*(.5f + Noise(L*.9f, 81));
    float n = (1 - Hash(L + 1, 903))*3.5f*(.5f + Noise((L + 1)*.9f, 81));
    float yf = fminf(fmaxf(y/fmaxf(Hend, 1.0f), 0.0f), 1.3f);
    return Lerp(a, n, Smooth(.8f, 1, f)) + 3.0f*yf*yf + .6f*(Noise(y*1.7f, 82) - .5f);
}
static float NearEndH() { float hm; NearJutY(nearRX, 1, &hm); return NearHeight(nearRX, hm)*.78f; }

// big rounded outcrops (adds depth)
static float NearOutcrop(float x, float y) {
    float m = Noise(x*.09f + 3, y*.16f)*2.2f + Noise(x*.21f + 17, y*.33f)*1.0f + Noise(x*.55f + 41, y*.8f)*.35f;
    float t = m/3.55f;
    return (t*t*(3 - 2*t))*3.4f - 1.7f;
}
// layers only show strongly in two bands (like the photo), and only along some stretches
static float NearLayerMask(float x, float yf) {
    float band = fmaxf(Smooth(.12f, 0, fabsf(yf - .48f)), .8f*Smooth(.10f, 0, fabsf(yf - .22f)));
    return 0.0f + .85f*band*Smooth(.35f, .6f, Noise(x*.05f, 90));
}

static void NearCliffBuild(Builder &b) {
    NearSetup(); NearStrataInit(); NearColsInit(nearLX, nearRX, 7);
    const float DX = .2f; const int RY = 90, NT = 40, K = RY + 1 + NT;
    int ncol = (int)((nearRX - nearLX)/DX);
    vector<Vector3> P(K), Q(K), lastQ(K); vector<float> pu(K), qu(K);
    for (int c = 0; c <= ncol; c++) {
        float x = nearLX + c*DX, hm;
        NearJutY(x, 1, &hm);
        float H = NearHeight(x, hm)*.78f, front = NearFront(x);
        for (int r = 0; r <= RY; r++) {
            float y = H*r/RY, sc = NearStrata(x, y);
            float bedShift = (Noise(y*.3f, x*.08f + 5) - .5f)*3.0f + (Noise(x*.7f, y*.6f + 9) - .5f)*.8f;   // smooth, no per-layer jumps
            float jut = NearJutY(x + bedShift, (float)r/RY, 0);
            float dz = jut + NearLayerDepth(x, sc)*NearLayerMask(x, (float)r/RY) + 1.6f*NearOutcrop(x, y)*(1 - Smooth(nearRX - 8, nearRX, x))
                     + (Noise(x*.5f, y*.6f) - .5f)*.7f + (Noise(x*1.6f + 30, y*1.8f) - .5f)*.12f;
            dz += NearOverhang(x, (float)r/RY);
            if (r > RY - 10) dz -= powf((r - (RY - 10))/10.0f, 2)*(1.5f + 2.0f*Noise(x*.4f, 31));
            Q[r] = Vector3{ x, y - .3f, front + dz };
            qu[r] = sc + 1;
        }
        float zlip = Q[RY].z;
        for (int t = 1; t <= NT; t++) {
            float sb = NearTopBack()*t/NT; float y = NearTop(x, H, sb);
            Q[RY + t] = Vector3{ x, y - .3f, zlip - sb }; qu[RY + t] = qu[RY];
        }
        { float e = Smooth(nearRX - 10, nearRX, x), Hend = NearEndH();
          for (int k = 0; k < K; k++) Q[k].x -= e*NearEndCut(Q[k].y + .3f, Hend); }
        { const float RAD = 5.0f; float u = fminf(fmaxf((x - (nearRX - RAD))/RAD, 0.0f), 1.0f);
          float back = RAD*(1 - sqrtf(fmaxf(1 - u*u, 0.0f)));
          for (int k = 0; k <= RY; k++) { float yf = (float)k/RY; float wob = 1 + .3f*(Noise(yf*6, 71) - .5f); Q[k].z -= back*wob + 2.5f*u*u*yf*yf; } }
        if (c == ncol) for (int k = 0; k < K; k++) lastQ[k] = Q[k];
        if (c > 0)
            for (int k = 0; k < K - 1; k++) {
                b.Vert(P[k], WHITE, pu[k]); b.Vert(Q[k], WHITE, qu[k]); b.Vert(Q[k+1], WHITE, qu[k+1]);
                b.Vert(P[k], WHITE, pu[k]); b.Vert(Q[k+1], WHITE, qu[k+1]); b.Vert(P[k+1], WHITE, pu[k+1]);
            }
        if (c == 0)
            for (int k = 0; k < K - 2; k++) { b.Vert(Q[K-1], WHITE, qu[K-1]); b.Vert(Q[k], WHITE, qu[k]); b.Vert(Q[k+1], WHITE, qu[k+1]); }
        P = Q; pu = qu;
    }
    {   // end wall: grows straight back from the face's last edge, only dents inward (can't poke out past the edge)
        float x = nearRX, hm; NearJutY(x, 1, &hm);
        float H = NearHeight(x, hm)*.78f, zlip = lastQ[RY].z, zEnd = zlip - NearTopBack();
        const int NZ = 140;
        vector<Vector3> A(RY + 1), B(RY + 1); vector<float> au(RY + 1), bu(RY + 1);
        for (int c = 0; c <= NZ; c++) {
            float t = (float)c/NZ;
            for (int r = 0; r <= RY; r++) {
                float z = Lerp(lastQ[r].z, zEnd, t);
                float sb = zlip - z, h = sb <= 0 ? H : fmaxf(NearTop(x, H, sb), .02f);
                float y = h*r/RY, back = lastQ[r].z - z;
                float rel = (Noise(z*.4f + 7, y*.5f) - .5f)*2.4f + NearOutcrop(z + 300, y) - .9f;
                rel = fminf(rel, 0.0f)*Smooth(0, 3, back);                      // inward only, fades in from the corner
                if (r > RY - 4) rel -= powf((r - (RY - 4))/4.0f, 2)*1.8f*Smooth(0, 3, back);
                // the stepped edge outline stays at the corner; going back it eases into a smooth, worn surface (no stripes)
                float yf = fminf(y/fmaxf(H, 1.0f), 1.3f);
                float xs = nearRX - (1.75f + (Noise(y*.3f, 83) - .5f)*2.5f + 3.0f*yf*yf);
                B[r] = Vector3{ Lerp(lastQ[r].x, xs, Smooth(0, 6, back)) + rel, y - .3f, z };
                bu[r] = NearStrata(x, y) + 1;
            }
            if (c > 0)
                for (int k = 0; k < RY; k++) {
                    b.Vert(A[k], WHITE, au[k]); b.Vert(B[k], WHITE, bu[k]); b.Vert(B[k+1], WHITE, bu[k+1]);
                    b.Vert(A[k], WHITE, au[k]); b.Vert(B[k+1], WHITE, bu[k+1]); b.Vert(A[k+1], WHITE, au[k+1]);
                }
            A = B; au = bu;
        }
    }
    int seed = 40;
    for (int k = 0; k < 4; k++) {
        float x = (nearX0[k] + nearX1[k])/2, w = nearX1[k] - nearX0[k], d = nearDs[k];
        seed += 85;
        for (int i = 0; i < 14; i++) {
            float s = .5f + 1.8f*powf(Hash(seed, i), 2);
            b.Blob(Vector3{ x + (Hash(i, seed) - .5f)*w*1.3f, s*.3f, -d + 1 + 5*Hash(seed + 1, i) },
                   Vector3{ s*1.3f, s*.7f, s }, WHITE, .8f, Hash(seed + 2, i)*6, 8, 6);
        }
    }
}

// ---------- near cliff, part 2: a chain of low rock outcrops running from the cliff's end out into the water ----------
static Vector3 shelfS, shelfE; static float shelfLen;
static const int SHELF_N = 14;                 // number of separate rock masses
static Vector3 shelfC[SHELF_N]; static float shelfR[SHELF_N], shelfH[SHELF_N], shelfAng[SHELF_N], shelfStretch[SHELF_N];

static void NearShelfInit() {
    NearSetup();
    shelfS = Vector3{ nearRX - 3.0f, 0, NearFront(nearRX) - 6.0f };   // tucked in behind the cliff's end
    shelfE = Vector3{ 4.0f, 0, shelfS.z };                              // tip out in the water, same distance back as the start
    float dx = shelfE.x - shelfS.x, dz = shelfE.z - shelfS.z; shelfLen = sqrtf(dx*dx + dz*dz);
    float px = -dz/shelfLen, pz = dx/shelfLen;                          // sideways direction
    for (int i = 0; i < SHELF_N; i++) {
        float t = (i + .5f*Hash(i, 601))/(SHELF_N - .5f);
        float bend = -sinf(t*PI)*5.0f - Hash(i, 602)*2.5f;        // the chain curves, not a straight bar
        shelfC[i] = Vector3{ Lerp(shelfS.x, shelfE.x, t) + px*bend, 0, Lerp(shelfS.z, shelfE.z, t) + pz*bend };
        shelfR[i] = Lerp(8.0f, 4.0f, t)*(.85f + .35f*Hash(i, 603));         // bigger masses near the cliff
        shelfH[i] = Lerp(6.5f, 2.0f, t)*(.5f + .8f*Hash(i, 604));         // each mass its own height
        shelfAng[i] = atan2f(dz, dx) + (Hash(i, 605) - .5f)*.5f;        // each mass turned its own way
        shelfStretch[i] = 1.3f + .9f*Hash(i, 606);                        // elongated along its own direction
    }
}
static int shelfWho = 0;                     // which rock mass the last height came from
// height of the rock at (x, z); below zero means no rock (water / sand)
static float NearShelfHeight(float x, float z) {
    float best = -2.0f;
    for (int i = 0; i < SHELF_N; i++) {
        float dx = x - shelfC[i].x, dz = z - shelfC[i].z, ca = cosf(shelfAng[i]), sa = sinf(shelfAng[i]);
        float u = (dx*ca + dz*sa)/shelfStretch[i], v = -dx*sa + dz*ca;
        float ang = atan2f(v, u);                                         // ragged outline
        float r = shelfR[i]*(1 + .28f*(Noise(ang*1.6f + i*7, 1.0f) - .5f) + .18f*(Noise(ang*4.1f + i*3, 2.0f) - .5f));
        float d = sqrtf(u*u + v*v)/r;                                     // 0 at the middle, 1 at the edge
        float top = shelfH[i]*(1 - .25f*d*d);                             // flat-ish top
        // stepped sides: flat treads with steep risers instead of one rounded slope
        float e = Clamp((d - .6f)/.4f + (Noise(x*.45f, z*.45f) - .5f)*.12f, 0, 1); // 0 inside, 1 at the outer edge
        float k = e*2.0f; // 2 steps
        float st = (floorf(k) + Smooth(.7f, 1.0f, k - floorf(k)))/2.0f;
        float side = 1 - st;
        float ledge = .45f*shelfH[i]*(1 - Smooth(1.0f, 1.18f, d))*(1 - side);   // a ledge partway down
        float h = fmaxf(top*side, ledge);
        h += (Noise(x*.35f, z*.35f) - .5f)*.5f*Smooth(.6f, .9f, 1 - d) + (Noise(x*1.1f, z*1.1f) - .5f)*.15f;
        if (d < 1.25f && h - (d > 1.18f ? 2.0f : 0) > best) { best = h - (d > 1.18f ? 2.0f : 0); shelfWho = i; }
    }
    // low continuous rock platform under the chain, so the masses read as one shelf, not separate islands
    float t = Clamp(((x - shelfS.x)*(shelfE.x - shelfS.x) + (z - shelfS.z)*(shelfE.z - shelfS.z))/(shelfLen*shelfLen), 0, 1);
    float cz = Lerp(shelfS.z, shelfE.z, t) - sinf(t*PI)*5.0f - 1.2f, cx = Lerp(shelfS.x, shelfE.x, t);
    float w = Lerp(9.0f, 4.5f, t)*(1 + .25f*(Noise(x*.15f, 7.0f) - .5f));
    float dd = sqrtf((x - cx)*(x - cx) + (z - cz)*(z - cz))/w;
    float base = (Lerp(1.6f, .8f, t) + (Noise(x*.4f, z*.4f) - .5f)*.3f)*(1 - Smooth(.75f, 1.0f, dd)) - 2.0f*Smooth(1.0f, 1.1f, dd);
    if (dd < 1.15f && base > best) { best = base; shelfWho = SHELF_N; }
    return best;
}
static void NearShelfBuild(Builder &b) {
    NearShelfInit(); NearStrataInit();
    float x0 = fminf(shelfS.x, shelfE.x) - 16, x1 = fmaxf(shelfS.x, shelfE.x) + 16;
    float z0 = fminf(shelfS.z, shelfE.z) - 16, z1 = fmaxf(shelfS.z, shelfE.z) + 16;
    const float STEP = .25f;
    int nx = (int)((x1 - x0)/STEP), nz = (int)((z1 - z0)/STEP);
    vector<float> H((nx + 1)*(nz + 1)), M((nx + 1)*(nz + 1));
    for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) { H[j*(nx + 1) + i] = NearShelfHeight(x0 + i*STEP, z0 + j*STEP); M[j*(nx + 1) + i] = 100 + shelfWho; }
    for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) H[j*(nx + 1) + i] = NearShelfHeight(x0 + i*STEP, z0 + j*STEP);
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) {
        int k = j*(nx + 1) + i;
        float h00 = H[k], h10 = H[k + 1], h01 = H[k + nx + 1], h11 = H[k + nx + 2];
        if (fmaxf(fmaxf(h00, h10), fmaxf(h01, h11)) < -.2f) continue;    // no rock here
        Vector3 a = { x0 + i*STEP, fmaxf(h00, -1.5f), z0 + j*STEP }, c = { a.x + STEP, fmaxf(h10, -1.5f), a.z };
        Vector3 d = { a.x, fmaxf(h01, -1.5f), a.z + STEP }, e = { a.x + STEP, fmaxf(h11, -1.5f), a.z + STEP };
        float m = M[k];                                                   // 100 + mass index: tells the shader this is the shelf
        b.Vert(a, WHITE, m); b.Vert(d, WHITE, m); b.Vert(e, WHITE, m);
        b.Vert(a, WHITE, m); b.Vert(e, WHITE, m); b.Vert(c, WHITE, m);
    }
    // a few dark boulders around the tip
    for (int i = 0; i < 14; i++) {
        float t = .6f + .5f*Hash(i, 501);
        float x = Lerp(shelfS.x, shelfE.x, t) + (Hash(i, 502) - .5f)*12, z = Lerp(shelfS.z, shelfE.z, t) + (Hash(i, 507) - .5f)*12;
        float sz = .5f + 1.5f*powf(Hash(i, 503), 2);
        b.Blob(Vector3{ x, fmaxf(NearShelfHeight(x, z), 0) + sz*.2f, z }, Vector3{ sz*1.4f, sz*.6f, sz }, WHITE, .7f, Hash(i, 504)*6, 10, 7);
    }
}

static void NearShelf()
{
    static Model model;
    static bool built = false;

    if (!built)
    {
        Builder builder;

        NearShelfBuild(builder);

        model = builder.Upload();

        model.materials[0].shader =
            LoadShaderFromMemory(NEAR_VS, NEAR_FS);

        built = true;
    }

    rlDisableBackfaceCulling();

    DrawModel(model, {0,0,0}, 1, WHITE);

    rlEnableBackfaceCulling();
}

static void NearCliff() {
    static Model m; static bool built = false;
    if (!built) {
        built = true;
        Builder b;
        NearCliffBuild(b);
        m = b.Upload();
        m.materials[0].shader = LoadShaderFromMemory(NEAR_VS, NEAR_FS);
    }
    rlDisableBackfaceCulling();
    DrawModel(m, {0,0,0}, 1, WHITE);
    rlEnableBackfaceCulling();
}
// =================== end NEAR CLIFF ===================

static const char* SKY_FS = R"(
#version 330

in vec2 fragTexCoord;
out vec4 finalColor;

uniform float time;
uniform vec2 resolution;

float hash(vec2 p)
{
    vec3 p3 = fract(
        vec3(p.xyx) * 0.1031
    );

    p3 += dot(
        p3,
        p3.yzx + 33.33
    );

    return fract(
        (p3.x + p3.y) * p3.z
    );
}

float noise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);

    f = f*f*(3.0 - 2.0*f);

    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));

    return mix(
        mix(a, b, f.x),
        mix(c, d, f.x),
        f.y
    );
}

// Fractal Brownian motion
float fbm(vec2 p)
{
    float value = 0.0;
    float amplitude = 0.5;

    for (int i = 0; i < 5; i++)
    {
        value += amplitude * noise(p);

        p *= 2.0;
        amplitude *= 0.5;
    }

    return value;
}

void main()
{
    vec2 uv = gl_FragCoord.xy / resolution;

    // Sky gradient
    vec3 horizon = vec3(0.79, 0.85, 0.91);
    vec3 upperSky = vec3(0.42, 0.65, 0.86);

    vec3 sky = mix(
        horizon,
        upperSky,
        smoothstep(0.0, 1.0, uv.y)
    );

    // Cloud coordinates
    vec2 p = uv;
    
    // Moderate horizontal stretching
    p.x *= 4.5;
    p.y *= 9.0;

    // Wind movement
    p.x += time * 0.05;

    // Domain warping
    float warpX = fbm(p * 0.65);
    float warpY = fbm(p * 0.65 + vec2(17.3, 8.2));

    vec2 warped = p + vec2(
       (warpX - 0.5) * 1.2,
       (warpY - 0.5) * 0.7
    );
     
    warped.y +=
    0.18 * sin(warped.x * 1.1 + time * 0.002)
    + 0.08 * sin(warped.x * 2.3); 
     
    // Cloud density at multiple scales
    float large = fbm(warped * 0.45);
    float medium = fbm(warped * 1.4);
    float fine = fbm(warped * 3.2);

    float density =
       large * 0.70 +
       medium * 0.23 +
       fine * 0.07;
    
    float thinCloud = smoothstep(
         0.30,
         0.70,
         large
    ) * 0.35;
    
    float thickCloud = smoothstep(
        0.48,
        0.72,
        density
    ) * 0.65;
       
    // Soft cloud edges
    float clouds = clamp(
        thinCloud + thickCloud,
        0.0,
        1.0
    );
    
    // Clouds concentrated higher in the sky
    float altitudeMask = smoothstep(
        0.35,
        0.85,
        uv.y
    );

    clouds *= altitudeMask;

    // Cloud color
    vec3 cloudColor = vec3(0.96, 0.97, 0.98);

    // Blend clouds into sky
    vec3 color = mix(
        sky,
        cloudColor,
        clouds * 0.9
    );

    finalColor = vec4(color, 1.0);
}
)";


int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1344, 756, "Trilobite Shore");
    SetTargetFPS(60);
    Layout();
    HillLayout();
    Builder solid, sea;
    Terrain(solid, sea);
    SandHill(solid);
    RockPlatform(solid);
    RockShoals(solid);
    ShoalStones(solid);
    float bugs[][4] = {{697,630,.85f,-.7f},{800,676,.82f,1.25f},{645,596,.6f,-1.1f},{820,560,.65f,1.4f},{915,529,.55f,1.6f}};
    for (auto &q : bugs) Trilobite(solid, q[0], q[1], q[2], q[3]);
    Model world = solid.Upload(), water = sea.Upload(); 
    
    Shader sh = LoadShaderFromMemory(VS, FS);
    Shader skyShader = LoadShaderFromMemory(
    nullptr,
    SKY_FS
    );

    int skyTimeLoc = GetShaderLocation(
      skyShader,
      "time"
    );

    int skyResolutionLoc = GetShaderLocation(
       skyShader,
       "resolution"
    );
    water.materials[0].shader = sh;
    int tLoc = GetShaderLocation(sh, "t"), eyeLoc = GetShaderLocation(sh, "eye");
    float yaw = 0, pitch = 0, zoom = 1;

   while (!WindowShouldClose()) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            Vector2 d = GetMouseDelta();
            yaw = Clamp(yaw - d.x*.003f, -.65f, .65f);
            pitch = Clamp(pitch + d.y*.002f, -.12f, .6f);
        }
        zoom = Clamp(zoom - GetMouseWheelMove()*.07f, .35f, 1.35f);
        if (IsKeyPressed(KEY_R)) { yaw = pitch = 0; zoom = 1; }

        Vector3 target = {0,1,-13}, off = {0,4,13};
        off = Vector3RotateByAxisAngle(off, {1,0,0}, -pitch);
        off = Vector3RotateByAxisAngle(Vector3Scale(off, zoom), {0,1,0}, yaw);
        Vector3 eye = Vector3Add(target, off);
        eye.y = fmaxf(eye.y, 1.6f);
        Vector3 fwd = Vector3RotateByAxisAngle(Vector3RotateByAxisAngle({0,0,-1}, {1,0,0}, -pitch), {0,1,0}, yaw);
        Camera3D cam = { eye, Vector3Add(eye, fwd), {0,1,0}, 50, CAMERA_PERSPECTIVE };
        float t = (float)GetTime();
        Vector2 resolution = {
           (float)GetScreenWidth(),
           (float)GetScreenHeight()
        };

        SetShaderValue(
            skyShader,
            skyTimeLoc,
            &t,
            SHADER_UNIFORM_FLOAT
        );

        SetShaderValue(
            skyShader,
            skyResolutionLoc,
            &resolution,
            SHADER_UNIFORM_VEC2
        );
        SetShaderValue(sh, tLoc, &t, SHADER_UNIFORM_FLOAT);
        SetShaderValue(sh, eyeLoc, &eye, SHADER_UNIFORM_VEC3);

        BeginDrawing();

        ClearBackground(SKYBLUE);

        // Render procedural sky
        BeginShaderMode(skyShader);

        DrawRectangle(
           0,
           0,
           GetScreenWidth(),
           GetScreenHeight(),
           WHITE
        );

        EndShaderMode();

        // Render 3D environment
        BeginMode3D(cam);
        
        FarCliff();
        MidCliff();
        NearCliff();
        NearShelf();
        
        DrawModel(world, {0,0,0}, 1, WHITE);
        rlDisableDepthMask();
        DrawModel(water, {0,0,0}, 1, WHITE);
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
        EndMode3D();
        DrawText("Drag to look, wheel to zoom, R to reset", 14, GetScreenHeight()-28, 18, WHITE);
        EndDrawing();
    }
    UnloadModel(world); UnloadModel(water); UnloadShader(sh); UnloadShader(skyShader); 
    CloseWindow();
}
