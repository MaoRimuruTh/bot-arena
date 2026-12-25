// The title screen: a painted-by-code landscape (tools/title renders it) that breathes in WebGL.
// Two pictures take turns, one per visit: a winged black dragon and a long red-gold one. Each has a wide and a
// tall version and a grey atlas of six maps (depth, water, glow / head, wings, boat) that tells the shader what moves.
import { h, lsGet, lsSet } from "./util.js?v=20261225180128";
import { Sfx } from "./sfx.js?v=20261225180128";

const ART = ["wing", "long"], REV = "?v=2"; // REV: raise it when a picture is drawn again (the service worker keeps the old one otherwise)
// where the eye goes, for cropping (x, y from the top left) and where the water starts, per picture
const VIEW = { w: { fx: 0.6, fy: 0.42 }, p: { fx: 0.1, fy: 0.3 } };
const HORIZON = { "wing-w": 0.741, "long-w": 0.741, "wing-p": 0.6, "long-p": 0.605 };
// the open mouth of each dragon: x, y in the picture and how steeply it points down
const MOUTH = { "wing-w": [0.520, 0.150, 0.35], "long-w": [0.580, 0.300, 0.45], "wing-p": [0.190, 0.172, 0.35], "long-p": [0.290, 0.268, 0.45] };
let el = null, box = null, stopGl = null, onStart = null, entered = false;

export const Title = {
  get on() { return !!el; },
  // shown once per browser session, and only when the visit starts at the lobby (a link into a room or a deck goes straight there)
  wanted() { try { if (sessionStorage.getItem("bot.title")) return false; } catch { return false; } return /^#?(play)?$/.test(location.hash); },
  open() {
    if (el) return; const n = (lsGet("bot.titleArt", Math.random() < 0.5 ? 0 : 1) + 1) % ART.length; lsSet("bot.titleArt", n);
    box = h("div", { class: "tt-act" });
    const cv = h("canvas", { class: "tt-cv", "aria-hidden": "true" }), pic = h("div", { class: "tt-pic", "aria-hidden": "true" });
    el = h("section", { class: "title", "aria-label": "BoT Arena" }, pic, cv, h("div", { class: "tt-shade", "aria-hidden": "true" }),
      h("h1", { class: "tt-logo" }, h("img", { src: "assets/title/logo.webp", alt: "BoT Arena, Battle of Talingchan", width: 1400, height: 561, decoding: "async" })), box);
    document.body.append(el); document.documentElement.classList.add("titled");
    stopGl = scene(ART[n], cv, pic);
  },
  say(text) { if (!el) return; box.replaceChildren(h("div", { class: "tt-load", role: "status" }, h("span", null, text), h("i", { "aria-hidden": "true" }))); },
  login(go, err, note) {
    if (!el) this.open();
    box.replaceChildren(h("button", { class: "btn gold lg", onclick: (e) => { entered = true; go(e); } }, "เข้าสู่ระบบด้วย Google"), err ? h("div", { class: "tt-err", role: "alert" }, err) : null, h("p", { class: "tt-note" }, note));
  },
  // everything is loaded: wait for a tap or a key (this is also the gesture that lets the browser play sound)
  ready(start) {
    if (!el) return start(); onStart = start; if (entered) return begin(); // signing in was already the tap
    const go = h("button", { class: "tt-go" }, matchMedia("(pointer:coarse)").matches ? "แตะเพื่อเริ่ม" : "คลิกหรือกดปุ่มใดก็ได้เพื่อเริ่ม");
    box.replaceChildren(go);
    el.addEventListener("click", begin); addEventListener("keydown", key);
  },
  close(now) {
    if (!el) return; const e = el; el = null; removeEventListener("keydown", key); document.documentElement.classList.remove("titled");
    const end = () => { if (stopGl) stopGl(); stopGl = null; e.remove(); };
    if (now) return end(); e.classList.add("out"); setTimeout(end, 750);
  },
};
function key(e) { if (e.ctrlKey || e.metaKey || e.altKey || e.repeat || /^(Tab|Shift|Control|Alt|Meta|CapsLock|F\d+|OS|Dead|Unidentified)$/.test(e.key)) return; e.preventDefault(); begin(); }
function begin() { const s = onStart; if (!s || !el) return; onStart = null; try { sessionStorage.setItem("bot.title", "1"); } catch {} Sfx.play("summon"); s(); Title.close(); }

const VS = "attribute vec2 p;void main(){gl_Position=vec4(p,0.,1.);}";
const FS = `precision highp float;
uniform sampler2D A,M;uniform vec2 R,S,F,C;uniform float T,Z,I,H;uniform vec4 B;
float h2(vec2 p){p=fract(p*vec2(123.34,345.45));p+=dot(p,p+34.345);return fract(p.x*p.y);}
float n2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h2(i),h2(i+vec2(1,0)),f.x),mix(h2(i+vec2(0,1)),h2(i+vec2(1,1)),f.x),f.y);}
float fb(vec2 p){float s=0.,a=.5;for(int i=0;i<4;i++){s+=a*n2(p);p=p*2.03+17.1;a*=.5;}return s;}
float m(vec2 u,float cx,float cy){u=clamp(u,vec2(.004),vec2(.996));return texture2D(M,(u+vec2(cx,cy))/vec2(3.,2.)).r;}
void main(){
 vec2 q=gl_FragCoord.xy/R;q.y=1.-q.y;                       // screen, from the top left
 vec2 u=F+(q-F)*S*Z;                                         // picture
 // the picture itself holds still: stretching it to fake a moving dragon looked like a photo being resized
 vec2 v=u;float d=m(v,0.,0.);
 float sky=1.-smoothstep(.02,.07,d);
 float he=m(v,0.,1.),wi=m(v,1.,1.),bo=m(v,2.,1.);
 vec2 w=v;
 w-=bo*vec2(sin(T*.6)*.0012,sin(T*1.05)*.0030);
 // water: long swells far away, quick ripples near
 float wa=m(v,1.,0.)*(1.-smoothstep(.05,.4,bo));float gl=0.;
 if(wa>.02){float z=1.7/max(v.y-H,.004);float x=(v.x-.5)*z;float a=sin(z*.55+x*.10-T*1.25)+.7*sin(z*1.15-x*.32-T*1.9+1.7)+.5*sin(z*.32+x*.55+T*.9);float b=n2(vec2(x*.9-T*.35,z*1.6-T*1.1))-.5;
  float k=smoothstep(.10,.55,40./(40.+z));w+=wa*vec2(a*.0011+b*.0060,a*.0010+b*.0022)*k*1.7;gl=b*wa*k;}
 vec3 c=texture2D(A,clamp(w,.002,.998)).rgb;
 // clouds slide: two copies of the sky, half a cycle apart, hide each other's jump
 if(sky>.01){float p1=fract(T/22.),p2=fract(T/22.+.5);vec2 f=vec2(.055,-.006)*(.35+.65*(1.-v.y/H));vec2 a=v-f*(p1-.5),b=v-f*(p2-.5);
  float sa=1.-smoothstep(.02,.05,m(a,0.,0.)),sb=1.-smoothstep(.02,.05,m(b,0.,0.));vec3 ca=mix(c,texture2D(A,clamp(a,.002,.998)).rgb,sa),cb=mix(c,texture2D(A,clamp(b,.002,.998)).rgb,sb);
  float e=abs(p1-.5)*2.;c=mix(c,mix(ca,cb,e),sky*(1.-smoothstep(.0,.25,max(he,wi))));}
 c*=1.+gl*.55;
 // living light: eyes, throat, lantern, pearl
 float g=m(w,2.,0.);float fl=.72+.28*sin(T*2.1)+.22*(n2(vec2(T*5.,3.))-.5)*2.;c+=vec3(1.,.46,.13)*g*(.25+.75*g)*.56*fl;
 // breath: hot haze rolling out of the open mouth, in and out with the glow in the throat
 float asp=B.w;vec2 bd=normalize(vec2(-1.,B.z)),bp=vec2((v.x-B.x)*asp,v.y-B.y);float s1=dot(bp,bd),n1=dot(bp,vec2(-bd.y,bd.x));
 float br=.5+.5*sin(T*.9);if(s1>-.01&&s1<.42){float wd=.014+s1*.30,up=n1-s1*s1*.55*sign(bd.x);vec2 bq=vec2(s1*9.-T*.75,up*15./(1.+s1*4.)+T*.05);float de=fb(bq)*fb(bq*2.1+7.);
  de*=exp(-up*up/(wd*wd))*smoothstep(-.01,.03,s1)*(1.-smoothstep(.08,.40,s1))*(.35+.65*br);vec3 hot=mix(vec3(1.,.50,.14),vec3(.86,.80,.76),smoothstep(.0,.13,s1));c=mix(c,hot,clamp(de*3.8,0.,.66));}
 // mist lying on the water
 float y=(v.y-H);float band=exp(-y*y*(y<0.?170.:900.));float mi=fb(vec2(v.x*4.6-T*.045,v.y*13.+T*.02))*fb(vec2(v.x*9.+T*.06,v.y*20.));
 c=mix(c,vec3(.98,.87,.74),clamp(band*mi*1.5*(1.-smoothstep(.55,.9,d)),0.,.55));
 // embers
 vec3 em=vec3(0.);for(int i=0;i<3;i++){float fi=float(i),s=7.+fi*6.;vec2 g2=vec2(q.x*R.x/R.y,q.y)*s+C*(6.-fi*2.)*s+vec2(sin(T*.25+fi)*.6+T*.10,T*(.34+.12*fi));vec2 id=floor(g2);float r=h2(id+fi*31.);if(r>.80){vec2 o=vec2(h2(id+1.7),h2(id+5.3))*.6+.2;o+=.13*vec2(sin(T*1.3+r*40.),cos(T*1.1+r*70.));float dd=length((fract(g2)-o)*vec2(1.,1.));float tw=.5+.5*sin(T*(2.+r*3.)+r*90.);em+=vec3(1.,.55,.18)*tw*(smoothstep(.045,.0,dd)+.25*smoothstep(.16,.0,dd));}}
 c+=em*(.30+.70*smoothstep(1.,.2,q.y));
 vec2 vg=q-.5;c*=1.-dot(vg,vg)*.42;c+=(h2(q*R+fract(T))-.5)*.012;
 gl_FragColor=vec4(c*I,1.);}`;

function scene(name, cv, pic) {
  const still = matchMedia("(prefers-reduced-motion: reduce)").matches; let dead = false, raf = 0, img = null, map = null, key = "";
  const fail = () => { cv.hidden = true; };
  const kind = () => (innerWidth / innerHeight >= 0.95 ? "w" : "p"), url = (k, x = "") => `assets/title/${name}-${k}${x}.webp${REV}`;
  const paint = () => { const k = kind(); pic.style.backgroundImage = `url(${url(k)})`; pic.style.backgroundPosition = `${VIEW[k].fx * 100}% ${VIEW[k].fy * 100}%`; };
  paint();
  let gl = null, U = null, ta = null, tm = null, size = [16, 9], scale = 1, t0 = 0, px = 0, py = 0, cx = 0, cy = 0, slow = 0, last = 0, seen = 0;
  const load = (src) => new Promise((ok, no) => { const i = new Image(); i.decoding = "async"; i.onload = () => ok(i); i.onerror = no; i.src = src; });
  async function use() { const k = kind(); if (k === key) return; key = k; paint(); try { [img, map] = await Promise.all([load(url(k)), load(url(k, "-m"))]); } catch { return fail(); } if (dead || key !== k) return; upload(); }
  function upload() { size = [img.naturalWidth, img.naturalHeight]; for (const [t, i, u] of [[ta, img, 0], [tm, map, 1]]) { gl.activeTexture(gl.TEXTURE0 + u); gl.bindTexture(gl.TEXTURE_2D, t); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGB, gl.RGB, gl.UNSIGNED_BYTE, i); for (const [p, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, p, v); }
    if (!raf) { t0 = performance.now(); raf = requestAnimationFrame(draw); } }
  function start() {
    gl = cv.getContext("webgl", { alpha: false, antialias: false, depth: false, powerPreference: "low-power" }); if (!gl) return fail();
    const mk = (type, src) => { const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s); if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s) || "shader"); return s; };
    try { const p = gl.createProgram(); gl.attachShader(p, mk(gl.VERTEX_SHADER, VS)); gl.attachShader(p, mk(gl.FRAGMENT_SHADER, FS)); gl.linkProgram(p); if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error("link"); gl.useProgram(p);
      U = {}; for (const n of ["A", "M", "R", "S", "F", "C", "T", "Z", "I", "H", "B"]) U[n] = gl.getUniformLocation(p, n); const b = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW); const a = gl.getAttribLocation(p, "p"); gl.enableVertexAttribArray(a); gl.vertexAttribPointer(a, 2, gl.FLOAT, false, 0, 0);
    } catch (e) { console.warn("title", e); return fail(); }
    gl.uniform1i(U.A, 0); gl.uniform1i(U.M, 1); ta = gl.createTexture(); tm = gl.createTexture(); use();
  }
  function draw(now) {
    if (dead) return; raf = requestAnimationFrame(draw); if (document.hidden || gl.isContextLost()) return;
    const dt = Math.min(100, now - last); last = now; seen++;
    if (seen > 20 && dt > 30) { if (++slow > 24) { slow = 0; if (scale > 0.6) scale *= 0.8; else if (dt > 70) { dead = true; return fail(); } } } else if (slow > 0) slow -= 0.5; // a slow graphics chip gets fewer pixels; a very slow one gets the still picture
    const dpr = Math.min(devicePixelRatio || 1, 1.75) * scale, W = Math.round(innerWidth * dpr), H = Math.round(innerHeight * dpr); if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; }
    const t = (now - t0) / 1000, k = key, ar = innerWidth / innerHeight, ia = size[0] / size[1], v = VIEW[k];
    const S = ar > ia ? [1, ia / ar] : [ar / ia, 1]; cx += (px - cx) * 0.04; cy += (py - cy) * 0.04;
    const amp = k === "p" ? 0.020 : 0.015;
    gl.viewport(0, 0, W, H); gl.uniform2f(U.R, W, H); gl.uniform2f(U.S, S[0], S[1]); gl.uniform2f(U.F, v.fx, v.fy); gl.uniform1f(U.H, HORIZON[name + "-" + k]);
    const mo = MOUTH[name + "-" + k]; gl.uniform4f(U.B, mo[0], mo[1], mo[2], ia); gl.uniform2f(U.C, cx * amp, cy * 0.6 * amp); gl.uniform1f(U.T, t + 40); gl.uniform1f(U.Z, 0.985); gl.uniform1f(U.I, Math.min(1, 0.15 + t / 1.4));
    gl.drawArrays(gl.TRIANGLES, 0, 3); if (seen === 1) cv.classList.add("on");
  }
  const move = (e) => { px = (e.clientX / innerWidth - 0.5) * 1.6; py = (e.clientY / innerHeight - 0.5) * 1.6; }, fit = () => { if (gl && U) use(); else paint(); };
  addEventListener("pointermove", move, { passive: true }); addEventListener("resize", fit);
  if (still) fail(); else start();
  return () => { dead = true; cancelAnimationFrame(raf); removeEventListener("pointermove", move); removeEventListener("resize", fit); if (gl) { const x = gl.getExtension("WEBGL_lose_context"); if (x) x.loseContext(); } };
}
