// SPDX-License-Identifier: GPL-3.0-or-later
#version 450
layout(push_constant) uniform ControllerHud {
    vec2 viewport;
    vec2 origin;
    float scale;
    uint buttons;
    uint triggers;
    vec4 sticks;
} hud;
layout(location = 0) out vec4 color;
float roundedBox(vec2 p, vec2 c, vec2 h, float r) {
    vec2 q = abs(p-c)-h+r;
    return length(max(q,0.0))+min(max(q.x,q.y),0.0)-r;
}
float circle(vec2 p, vec2 c, float r) { vec2 delta=(p-c)*vec2(hud.viewport.x/hud.viewport.y,1.0); return length(delta)-r; }
float stroke(float d,float w) { return 1.0-smoothstep(w-0.004,w+0.004,abs(d)); }
void main() {
    vec2 p=((gl_FragCoord.xy-hud.origin)/hud.viewport)/max(hud.scale,0.01);
    vec3 rgb=vec3(0.0); float alpha=0.0;
    float le=stroke(roundedBox(p,vec2(0.275,0.5),vec2(0.125,0.37),0.065),0.012);
    float re=stroke(roundedBox(p,vec2(0.725,0.5),vec2(0.125,0.37),0.065),0.012);
    vec3 blue=vec3(0.10,0.72,1.0), red=vec3(1.0,0.25,0.34);
    rgb=mix(rgb,blue,le); rgb=mix(rgb,red,re); alpha=max(le,re)*0.92;
    vec2 ls=vec2(0.275,0.34)+(hud.sticks.xy-vec2(0.5))*vec2(0.06,0.12);
    float lsRing=stroke(circle(p,vec2(0.275,0.34),0.052),0.008);
    float lsDot=stroke(circle(p,ls,0.042),0.008);
    float dpadUp=stroke(roundedBox(p,vec2(0.275,0.615),vec2(0.018,0.028),0.008),0.007);
    float dpadDown=stroke(roundedBox(p,vec2(0.275,0.705),vec2(0.018,0.028),0.008),0.007);
    float dpadLeft=stroke(roundedBox(p,vec2(0.230,0.66),vec2(0.028,0.018),0.008),0.007);
    float dpadRight=stroke(roundedBox(p,vec2(0.320,0.66),vec2(0.028,0.018),0.008),0.007);
    float dpad=max(max(dpadUp,dpadDown),max(dpadLeft,dpadRight));
    rgb=mix(rgb,((hud.buttons&(1u<<12))!=0u)?blue:vec3(0.68),max(lsRing,lsDot));
    rgb=mix(rgb,((hud.buttons&(1u<<5))!=0u)?blue:vec3(0.85,0.91,0.96),dpadUp);
    rgb=mix(rgb,((hud.buttons&(1u<<7))!=0u)?blue:vec3(0.85,0.91,0.96),dpadDown);
    rgb=mix(rgb,((hud.buttons&(1u<<4))!=0u)?blue:vec3(0.85,0.91,0.96),dpadLeft);
    rgb=mix(rgb,((hud.buttons&(1u<<6))!=0u)?blue:vec3(0.85,0.91,0.96),dpadRight);
    alpha=max(alpha,max(max(lsRing,lsDot),dpad)*0.9);
    const vec2 face[4]=vec2[4](vec2(0.725,0.32),vec2(0.675,0.37),vec2(0.775,0.37),vec2(0.725,0.42));
    const uint bits[4]=uint[4](2u,3u,0u,1u);
    for(int i=0;i<4;i++) {
        float ring=stroke(circle(p,face[i],0.023),0.007);
        bool pressed=(hud.buttons&(1u<<bits[i]))!=0u;
        rgb=mix(rgb,pressed?red:vec3(0.72,0.76,0.82),ring); alpha=max(alpha,ring*0.95);
    }
    vec2 rs=vec2(0.725,0.65)+(hud.sticks.zw-vec2(0.5))*vec2(0.06,0.12);
    float rsRing=stroke(circle(p,vec2(0.725,0.65),0.052),0.008);
    float rsDot=stroke(circle(p,rs,0.042),0.008);
    float shoulderL=stroke(roundedBox(p,vec2(0.275,0.145),vec2(0.055,0.010),0.007),0.007);
    float shoulderR=stroke(roundedBox(p,vec2(0.725,0.145),vec2(0.055,0.010),0.007),0.007);
    float triggerL=stroke(roundedBox(p,vec2(0.275,0.190),vec2(0.055,0.009),0.007),0.007);
    float triggerR=stroke(roundedBox(p,vec2(0.725,0.190),vec2(0.055,0.009),0.007),0.007);
    bool leftBumper=(hud.buttons&(1u<<8))!=0u;
    bool rightBumper=(hud.buttons&(1u<<9))!=0u;
    bool zl=((hud.triggers&255u)>8u)||((hud.buttons&(1u<<10))!=0u);
    bool zr=(((hud.triggers>>8)&255u)>8u)||((hud.buttons&(1u<<11))!=0u);
    rgb=mix(rgb,((hud.buttons&(1u<<13))!=0u)?red:vec3(0.68),max(rsRing,rsDot));
    rgb=mix(rgb,leftBumper?blue:vec3(0.65),shoulderL);
    rgb=mix(rgb,rightBumper?red:vec3(0.65),shoulderR);
    rgb=mix(rgb,zl?blue:vec3(0.55),triggerL);
    rgb=mix(rgb,zr?red:vec3(0.55),triggerR);
    alpha=max(alpha,max(max(rsRing,rsDot),max(max(shoulderL,shoulderR),max(triggerL,triggerR)))*0.9);
    float plus=max(stroke(roundedBox(p,vec2(0.725,0.83),vec2(0.028,0.006),0.003),0.006),
                   stroke(roundedBox(p,vec2(0.725,0.83),vec2(0.006,0.028),0.003),0.006));
    float minus=stroke(roundedBox(p,vec2(0.275,0.83),vec2(0.028,0.006),0.003),0.006);
    rgb=mix(rgb,vec3(0.9),max(plus,minus)); alpha=max(alpha,max(plus,minus)*0.9);
    color=vec4(rgb,alpha);
}
