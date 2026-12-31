// Trilobite Shore - raylib 5.x
// Controls: drag = look around, wheel = zoom, R = reset
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <cmath>
#include <vector>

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

static float Ground(float x, float z, Color *col) {
    Vector2 q = { x + (Fbm(x*.7f,z*.7f)-.5f)*1.4f, z + (Fbm(x*.7f+9,z*.7f)-.5f)*1.4f };
    float l = Sdf(land, q), far = Smooth(14, 60, -z);
    float y = l > 0 ? fminf(l*.12f, .35f + far*.6f) : -fminf(-l*(.2f + far*.2f), .55f + far*3);
    y += sinf((x*.5f - z)*11 + Fbm(x,z)*5)*.018f;
    Color c = y < 0 ? Color{182,174,136,255} : Color{201,169,130,255};
    if (col) *col = c;
    return y;
}

// Triangle soup with baked lighting
struct Builder {
    vector<float> pos, uv; vector<unsigned char> col;
    void Vert(Vector3 p, Color c, float u = 0) {
        pos.insert(pos.end(), {p.x,p.y,p.z}); uv.insert(uv.end(), {u,0});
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

static void Terrain(Builder &land3d, Builder &water) {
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
        for (int n : q) water.Vert({p[n].x, 0, p[n].z}, WHITE, -p[n].y);   // uv.x = depth
    }
}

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

static const char *VS = R"(#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord; uniform mat4 mvp;
out vec3 p; out float depth;
void main(){ p = vertexPosition; depth = vertexTexCoord.x; gl_Position = mvp*vec4(p,1.0); })";

static const char *FS = R"(#version 330
in vec3 p; in float depth; out vec4 o; uniform float t; uniform vec3 eye;
float h(vec2 q){ return fract(sin(dot(q,vec2(127.1,311.7)))*43758.5); }
float n(vec2 q){ vec2 i=floor(q), f=fract(q); f=f*f*(3.0-2.0*f);
  return mix(mix(h(i),h(i+vec2(1,0)),f.x), mix(h(i+vec2(0,1)),h(i+1.0),f.x), f.y); }
float wave(vec2 q){ return n(q*0.9+vec2(t*0.3,t*0.6))*0.6 + n(q*2.6-t*0.4)*0.25; }
void main(){
  if (depth < -0.02) discard;
  float dist = length(eye-p), h0 = wave(p.xz), a = 0.55/(1.0+dist*0.025);
  vec3 N = normalize(vec3((h0-wave(p.xz+vec2(0.08,0)))/0.08*a, 1.0, (h0-wave(p.xz+vec2(0,0.08)))/0.08*a));
  vec3 V = normalize(eye-p), R = reflect(-V,N);
  float F = 0.03 + 0.97*pow(1.0-max(dot(N,V),0.0), 4.0);
  vec3 body = mix(vec3(0.55,0.66,0.55), vec3(0.2,0.52,0.54), smoothstep(0.2,1.8,depth));
  body = mix(body, vec3(0.12,0.34,0.47), smoothstep(40.0,220.0,dist));
  float glint = pow(max(dot(R, normalize(vec3(0.35,0.45,-0.8))),0.0), 120.0);
  vec3 c = mix(body, vec3(0.7,0.8,0.9), F) + glint;
  float alpha = clamp(smoothstep(0.0,2.2,depth)*0.9 + F*0.7 + glint, 0.08, 0.96);
  float foam = smoothstep(0.1,0.0,depth)*n(p.xz*5.0+t)
    + smoothstep(1.2,0.0,abs(p.z+29.0+sin(p.x*0.3)*2.0))*step(7.0,p.x)*n(p.xz*2.5+t);
  foam = clamp(foam,0.0,1.0);
  o = vec4(mix(c, vec3(0.97), foam), max(max(alpha,foam), smoothstep(30.0,90.0,dist)));
})";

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
    return c.depth - c.stepBack*Smooth(c.breakAt - .04f, c.breakAt + .04f, yf);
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
        float mass = (yf > lip ? sinf(v*PI*.5f + .25f*PI) : 0)*(1 - Smooth(lip + thick*.8f, lip + thick + .05f, yf));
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

static void NearCliffBuild(Builder &b) {
    NearSetup();
    NearStrataInit();
    NearColsInit(nearLX, nearRX, 7);
    const float DX = .2f; const int RY = 90, NT = 40, K = RY + 1 + NT;
    int ncol = (int)((nearRX - nearLX)/DX);
    vector<Vector3> P(K), Q(K); vector<float> pu(K), qu(K);
    for (int c = 0; c <= ncol; c++) {
        float x = nearLX + c*DX, hm;
        NearJutY(x, 1, &hm);
        float H = NearHeight(x, hm)*.78f, front = NearFront(x);   // face lip; the crest behind it is taller
        for (int r = 0; r <= RY; r++) {
            float y = H*r/RY, sc = NearStrata(x, y);
            // column side walls: each bed ends at its own place (stepped, broken wall instead of one flat panel)
            float bedShift = (Hash((int)sc, 777) - .5f)*3.0f + (Noise(sc*.8f, x*.15f + 5) - .5f)*1.6f
                           + (Noise(x*.7f, y*1.3f + 9) - .5f)*.8f;
            float jut = NearJutY(x + bedShift, (float)r/RY, 0);
            float dz = jut + NearLayerDepth(x, sc)
                     + (Noise(x*.5f, y*.6f) - .5f)*.7f + (Noise(x*1.6f + 30, y*1.8f) - .5f)*.12f;  // rough surface
            dz += NearOverhang(x, (float)r/RY);                                  // overhangs and hollows
            if (r > RY - 10) dz -= powf((r - (RY - 10))/10.0f, 2)*(1.5f + 2.0f*Noise(x*.4f, 31));   // weathered edge rounds over
            Q[r] = Vector3{ x, y - .3f, front + dz };
            qu[r] = sc + 1;                                                    // uv.x = layer (+1; 0 = loose rock)
        }
        // top surface: slopes down going back, and follows the overall slope toward the sea
        // top surface: climbs back from the lip to a lumpy crest, then drops away
        float zlip = Q[RY].z;
        for (int t = 1; t <= NT; t++) {
            float sb = NearTopBack()*t/NT;
            float y = NearTop(x, H, sb);
            float zt = Lerp(zlip, front + 5, Smooth(0, 10, sb));   // the face's in-and-out fades out going back, so the hill isn't creased
            Q[RY + t] = Vector3{ x, y - .3f, zlip - sb };
            qu[RY + t] = qu[RY];                     // top surface keeps the lip's rock colour (no contour stripes)
        }
        {   // near the far end, each layer is cut back by its own amount (uneven end outline)
            float e = Smooth(nearRX - 10, nearRX, x), Hend = NearEndH();
            for (int k = 0; k < K; k++) Q[k].x -= e*NearEndCut(Q[k].y + .3f, Hend);
        }
        if (c > 0)
            for (int k = 0; k < K - 1; k++) {
                b.Vert(P[k], WHITE, pu[k]); b.Vert(Q[k], WHITE, qu[k]); b.Vert(Q[k+1], WHITE, qu[k+1]);
                b.Vert(P[k], WHITE, pu[k]); b.Vert(Q[k+1], WHITE, qu[k+1]); b.Vert(P[k+1], WHITE, pu[k+1]);
            }
        {   // round the whole far-end corner, bottom to top (quarter-round seen from above, like worn rock)
            const float RAD = 5.0f;                                       // corner radius
            float u = fminf(fmaxf((x - (nearRX - RAD))/RAD, 0.0f), 1.0f);  // 0 before the corner .. 1 at the very end
            float back = RAD*(1 - sqrtf(fmaxf(1 - u*u, 0.0f)));             // face curves back as it reaches the end
            for (int k = 0; k <= RY; k++) {
                float yf = (float)k/RY;
                float wob = 1 + .3f*(Noise(yf*6, 71) - .5f);               // not a perfect cylinder
                Q[k].z -= back*wob + 2.5f*u*u*yf*yf;                       // a little extra lean back near the top
            }
        }
        if (c == 0)
            for (int k = 0; k < K - 2; k++) {
                b.Vert(Q[K-1], WHITE, qu[K-1]); b.Vert(Q[k], WHITE, qu[k]); b.Vert(Q[k+1], WHITE, qu[k+1]);
            }
        P = Q; pu = qu;
    }
    // end wall: the same layers and columns continue around the end (no flat cut)
    {
        float x = nearRX, hm; NearJutY(x, 1, &hm);
        float H = NearHeight(x, hm)*.78f, front = NearFront(x), jut = NearJutY(x, 1, 0);
        const float DZ = .3f; int nzc = (int)((NearTopBack() + jut)/DZ);
        vector<Vector3> A(RY + 1), B(RY + 1); vector<float> au(RY + 1), bu(RY + 1);
        for (int c = 0; c <= nzc; c++) {
            float zb = -jut - 1 + c*DZ;                                         // distance back from the base line
            float sb = zb + jut, h = sb <= 0 ? H : fmaxf(NearTop(x, H, sb), .02f);   // same top as the rest
            for (int r = 0; r <= RY; r++) {
                float y = h*r/RY, sc = NearStrata(x, y);
                float rel = .6f*NearJutY(zb + nearLX + 3, (float)r/RY, 0)       // the end steps in and out too
                           + .6f*NearLayerDepth(zb + 300, sc) + (Noise(zb*.5f, y*.6f + 40) - .5f)*.7f
                           + (Noise(zb*.4f + 7, y*.5f) - .5f)*1.4f                       // bigger lumps, so it isn't flat
                           + (Noise(zb*1.3f + 7, y*1.6f) - .5f)*.35f;                    // small lumps
                if (r > RY - 4) rel -= powf((r - (RY - 4))/4.0f, 2)*1.8f;
                float t = fminf(fmaxf((zb + jut + 1)/5.0f, 0.0f), 1.0f);       // 0 at the front corner .. 1 five units back
                rel -= 5.0f*(1 - sqrtf(fmaxf(1 - (1 - t)*(1 - t), 0.0f)));     // same quarter-round as the face
                B[r] = Vector3{ x + 1.2f + rel - NearEndCut(y, H)*(.5f + Noise(zb*.12f, y*.7f)), y - .3f, front - zb };   // full relief, uneven end line
                bu[r] = sc + 1;
            }
            if (c > 0)
                for (int k = 0; k < RY; k++) {
                    b.Vert(A[k], WHITE, au[k]); b.Vert(B[k], WHITE, bu[k]); b.Vert(B[k+1], WHITE, bu[k+1]);
                    b.Vert(A[k], WHITE, au[k]); b.Vert(B[k+1], WHITE, bu[k+1]); b.Vert(A[k+1], WHITE, au[k+1]);
                }
            A = B; au = bu;
        }
    }
    // fallen rock at the foot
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
    Builder solid, sea;
    Terrain(solid, sea);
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
