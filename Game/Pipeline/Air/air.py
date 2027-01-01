"""What falls, drifts and hangs in the air: rain, splashes, run-off, snow, ash, dust, ground drift, steam and smoke.

Everything here moves in the vertex shader and is lit by the lamps it passes. Geometry and settings come from Source/StayLit/Air.inl.
What falls asks a small map of the roofs around the viewer (Roofs, 128 x 128 squares of half a metre, the height of the highest
thing in each) where it has to stop: nothing falls indoors, and it still falls outside the window.
    ed2.sh py Air/air.py      no files needed, ends with AIR DONE
"""
import os
here = os.path.dirname(os.path.abspath(__file__))
exec(compile(open(os.path.join(here, "..", "Surface", "surfaces.py"), encoding="utf-8").read().split("# ---- maps, skies")[0], "surfaces.py", "exec"))
BASE = "/Game/Night/Air"; LIB.make_directory(BASE)
CLOUD = must(LIB.load_asset("/Game/Night/Guns/FX/T_Noise"), "T_Noise")
BLEND, LIGHT, SHADE = ue.BlendMode, ue.TranslucencyLightingMode, ue.MaterialShadingModel

def begin(name, additive=False, light=LIGHT.TLM_VOLUMETRIC_NON_DIRECTIONAL):
    m = fresh(name, blend_mode=BLEND.BLEND_ADDITIVE if additive else BLEND.BLEND_TRANSLUCENT, two_sided=True, shading_model=SHADE.MSM_DEFAULT_LIT, translucency_lighting_mode=light)
    return m, {}
def pins(m, names, more):
    """The inputs a piece of code asks for by name; parameters are made once for each material."""
    got = more.setdefault("made", {}); out = {}
    for n in names.split():
        if n not in got:
            uv = {"UV": 0, "A": 1, "B": 2}
            if n in uv: got[n] = (node(m, ue.MaterialExpressionTextureCoordinate, coordinate_index=uv[n]), "")
            elif n == "S": got[n] = (node(m, ue.MaterialExpressionTime), "")
            elif n == "P": got[n] = (node(m, ue.MaterialExpressionWorldPosition, world_position_shader_offset=ue.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), "")
            elif n == "Eye": got[n] = (node(m, ue.MaterialExpressionCameraPositionWS), "")
            elif n == "Depth": got[n] = (node(m, ue.MaterialExpressionPixelDepth), "")
            elif n == "Noise": got[n] = tex(m, CLOUD)
            elif n in ("Roofs", "Edges", "Puffs"): got[n] = (node(m, ue.MaterialExpressionTextureObjectParameter, parameter_name=n, texture=CLOUD, sampler_type=LINEAR), "")
            else:
                v = more[n]; got[n] = scalar(m, n, v) if not isinstance(v, tuple) else (node(m, ue.MaterialExpressionVectorParameter, parameter_name=n, default_value=ue.LinearColor(*v)), "RGB" if len(v) == 3 else "RGBA")
        out[n] = got[n]
    return out
def handed(m, code, kind, names, more):
    """Worked out at the corners and handed to the pixels."""
    i = node(m, ue.MaterialExpressionVertexInterpolator); wire(custom(m, code, kind, **pins(m, names, more)), "", i, ""); return (i, "")
def put(m, code, kind, names, more, name, **extra): prop(m, custom(m, code, kind, **pins(m, names, more), **extra), "", name)
def finish(m, more, glow=True):
    prop(m, *pins(m, "Tint", more)["Tint"], "BASE_COLOR")
    if glow: put(m, "return Tint*(Glow+Flash);", 3, "Tint Glow Flash", more, "EMISSIVE_COLOR")
    LIB.save_loaded_asset(m); ue.log("AIR " + m.get_name())

# Height of the highest thing over a place. Where nobody has looked yet it is far below.
ROOF = """struct FTop{float At(Texture2D T,float2 p){int2 c=int2(floor(p/50.));return T.Load(int3(c&127,0)).r;}
float High(Texture2D T,float2 p){float2 o=p-12;return max(max(At(T,o),At(T,o+float2(24,0))),max(At(T,o+float2(0,24)),At(T,o+24)));}} top;"""
# How wide something has to be drawn: never under a pixel, and as wide as the lens makes it out of focus (Lens: opening in cm, focus in cm).
WIDE = "float Far=max(1,length(at-Eye));float Want=max(Half,max(Pixel*Far*.5,Lens.y>0?.5*Lens.x*abs(Far-Lens.y)/Lens.y:0));"
GONE = "return Eye-P-float3(0,0,90000);"
LINE = "float s=saturate(1-abs(UV.x*2-1)),h=saturate(1-abs(UV.y*2-1));return saturate(K*s*(2-s)*sqrt(h));"

# ---- rain ----------------------------------------------------------------------------------------
RAIN = ROOF + """float r1=frac(B.y*37.1+A.x*3.7),r2=frac(B.y*91.7+A.y*5.3);float3 V=float3(Wind.xy*(.8+.4*r1),-Speed*(.86+.28*r2));
float3 at=Eye+float3(0,0,Lift)+(frac(float3(A.xy,B.x)+frac(V/Box.xyz*S)-Eye/Box.xyz)-.5)*Box.xyz;float Len=Long*(.55+.9*r1),Half=Thin*(.6+.8*r2);float3 L=normalize(V);
float flat=length(at.xy-Eye.xy);bool dry=at.z-Len*.7<top.High(Roofs,at.xy)||flat<Inner||flat>Box.x*.5;""" + WIDE
RAINPINS = "P Eye A B S Box Wind Speed Lift Long Thin Inner Roofs Pixel Lens"
m, more = begin("M_Rainfall", True); more.update(Box=(3400, 3400, 1500, 0), Wind=(390, 168, 0, 0), Speed=1450, Lift=250, Long=24, Thin=.09, Inner=0, Pixel=.0012, Lens=(0, 0, 0, 0), Near=70, Thick=1, Glow=.012, Flash=0, Tint=(.74, .82, .92))
put(m, RAIN + "if(dry)" + GONE + "float3 X=normalize(cross(L,at-Eye));float2 k=UV*2-1;return at+X*k.x*Want+L*k.y*Len*.5-P;", 3, "UV " + RAINPINS, more, "WORLD_POSITION_OFFSET")
i = handed(m, RAIN + "return Thick*(.45+.55*r2)*min(1,Half/Want)*smoothstep(Near,Near*3.5,Far)*(1-smoothstep(Box.x*.36,Box.x*.5,flat));", 1, RAINPINS + " Near Thick", more)
put(m, LINE, 1, "UV", more, "OPACITY", K=i); finish(m, more)

# Where drops land: a small crown that is up and gone in an eighth of a second, another place every time. Only on ground that is level.
SPLASH = ROOF + """float c=S*(2.6+2.4*frac(B.y*13.7))+B.y*61+A.x*17;float n=fmod(floor(c),4096),t=frac(c)*2.2;float2 h=frac(sin(float2(n*12.9898+A.x*311.7+B.y*74.7,n*78.233+A.y*173.3+B.x*19.1))*43758.5453);
float3 at=Eye;at.xy+=(frac(h-Eye.xy/Box.xy)-.5)*Box.xy;float a=top.At(Roofs,at.xy);float2 o=float2(50,0);float e=max(max(abs(top.At(Roofs,at.xy+o)-a),abs(top.At(Roofs,at.xy-o)-a)),max(abs(top.At(Roofs,at.xy+o.yx)-a),abs(top.At(Roofs,at.xy-o.yx)-a)));
at.z=a+.2;float Half=Size*(.6+.9*frac(n*.37+B.y*5.1));bool dry=t>1||e>5||a<Eye.z-900||a>Eye.z+500;float Far=max(1,length(at-Eye));"""
m, more = begin("M_Splash", True); more.update(Box=(2000, 2000, 1, 0), Size=2.1, Thick=.8, Glow=.014, Flash=0, Tint=(.78, .85, .94))
put(m, SPLASH + "if(dry)" + GONE + "float3 X=normalize(cross(float3(0,0,1),Eye-at));return at+X*(UV.x*2-1)*Half+float3(0,0,(1-UV.y)*Half*1.7)-P;", 3, "UV P Eye A B S Box Size Roofs", more, "WORLD_POSITION_OFFSET")
i = handed(m, SPLASH + "return float3(saturate(t),frac(n*.61+B.y*9.3),Thick*(1-smoothstep(Box.x*.3,Box.x*.48,length(at.xy-Eye.xy)))*smoothstep(40,110,Far));", 3, "P Eye A B S Box Size Roofs Thick", more)
put(m, """float t=K.x,a=0;float2 q=float2(UV.x*2-1,(1-UV.y)*1.7);for(int j=0;j<6;j++){float r=frac(K.y*7.13+j*.617),x=(j/2.5-1)*(.35+.6*r),y=(1.5+1.5*r)*t-(2.2+.8*r)*t*t;a+=smoothstep(.17-.07*t,.03,length(q-float2(x*(.25+t),y)));}
a+=.7*smoothstep(.55+.5*t,0,length(q*float2(1,3.2)))*(1-t);return saturate(a*K.z*(1-t*t));""", 1, "UV", more, "OPACITY", K=i); finish(m, more)

# The ring a drop leaves on wet ground: it widens, thins out and is gone in less than half a second. Flat on the ground, a second one runs behind it.
RING = SPLASH.replace("B.y*61+A.x*17", "B.y*83+A.x*29")
m, more = begin("M_Ripple", True); more.update(Box=(2600, 2600, 1, 0), Size=9, Thick=1, Glow=.022, Flash=0, Tint=(.78, .85, .94))
put(m, RING + "if(dry)" + GONE + "return at+float3((UV*2-1)*Half,.3)-P;", 3, "UV P Eye A B S Box Size Roofs", more, "WORLD_POSITION_OFFSET")
i = handed(m, RING + "return float2(saturate(t),Thick*(1-smoothstep(Box.x*.25,Box.x*.46,length(at.xy-Eye.xy))));", 2, "P Eye A B S Box Size Roofs Thick", more)
put(m, """float r=length(UV*2-1),t=sqrt(K.x),w=.06+.07*t;float a=smoothstep(w,0,abs(r-t*.88))+.45*smoothstep(w,0,abs(r-t*.5))*step(.25,t);return saturate(a*K.y*(1-K.x)*(1-K.x*.4));""", 1, "UV", more, "OPACITY", K=i); finish(m, more)

# Water running off the edge of a roof. Edges holds up to 256 of them: x, y, top, foot; and along x, along y, how much, seed.
EAVE = """int id=int(A.x*256);float4 e=Edges.Load(int3(id,0,0)),w=Edges.Load(int3(id,1,0));float hole=floor(A.y*4),r=frac(sin(hole*12.9+w.w*78.2)*437.5),fall=max(20,e.z-e.w),last=sqrt(fall/490.);
float run=w.z*(.35+1.3*r);float c=S/last*(.8+.3*frac(B.y*3.1))+B.x*7+B.y*31;float t=frac(c);bool dry=e.z<=e.w||B.y>run;float z=e.z-490*t*t*last*last,Len=clamp(980*t*last*.022,1.5,15),Half=Thin*(.7+.7*r);
float3 at=float3(e.xy+w.xy*((hole+.5)/4-.5+.05*sin(floor(c)*9.1))*50+Wind.xy*.10*t*last,z);at.xy+=float2(sin(floor(c)*17.3+B.y*40),cos(floor(c)*11.9+B.y*70))*1.6*t;""" + WIDE
EAVEPINS = "P Eye A B S Edges Wind Thin Pixel Lens"
m, more = begin("M_Eaves", True); more.update(Wind=(390, 168, 0, 0), Thin=.16, Pixel=.0012, Lens=(0, 0, 0, 0), Thick=1, Glow=.012, Flash=0, Tint=(.76, .84, .93), Range=2600)
put(m, EAVE + "if(dry)" + GONE + "float3 L=float3(0,0,1),X=normalize(cross(L,at-Eye));return at+X*(UV.x*2-1)*Want-L*(UV.y*2-1)*Len*.5-P;", 3, "UV " + EAVEPINS, more, "WORLD_POSITION_OFFSET")
i = handed(m, EAVE + "return Thick*min(1,Half/Want)*(1-smoothstep(Range*.6,Range,Far))*smoothstep(25,80,Far);", 1, EAVEPINS + " Thick Range", more)
put(m, LINE, 1, "UV", more, "OPACITY", K=i); finish(m, more)

# ---- snow and ash ---------------------------------------------------------------------------------
# Flat is how much a flake shows its edge as it tumbles: 0 for snow, near 1 for ash. Live is the share of ash that still glows.
FLAKE = ROOF + """float r1=frac(B.y*37.1+A.x*3.7),r2=frac(B.y*91.7+A.y*5.3),r3=frac(B.y*53.9+B.x*7.1);float3 V=float3(Wind.xy*(.65+.7*r1),-Speed*(.6+.8*r2));
float a=S*(.5+r1)+r3*50;float3 w=float3(sin(a)+.5*sin(a*2.3+1),cos(a*.83)+.5*sin(a*1.9),.35*sin(a*1.3+2))*Sway*(.4+.9*r2);
float3 at=Eye+float3(0,0,Lift)+(frac(float3(A.xy,B.x)+frac(V/Box.xyz*S)-Eye/Box.xyz)-.5)*Box.xyz+w;float Half=Size*.5*(.45+1.3*r1*r1),flat=length(at.xy-Eye.xy);bool dry=at.z<top.At(Roofs,at.xy)+.5||flat<Inner||flat>Box.x*.5;""" + WIDE
FLAKEPINS = "P Eye A B S Box Wind Speed Lift Sway Size Inner Roofs Pixel Lens"
m, more = begin("M_Flakes"); more.update(Box=(3000, 3000, 1300, 0), Wind=(150, 60, 0, 0), Speed=120, Lift=150, Sway=16, Size=.7, Inner=0, Pixel=.0012, Lens=(0, 0, 0, 0), Near=45, Thick=.9, Flat=0, Live=0, Glow=0, Flash=0, Tint=(.86, .90, .95))
put(m, FLAKE + "if(dry)" + GONE + "float2 k=UV*2-1;float s,c;sincos(S*(1+2*r2)+r3*40,s,c);k.y*=1-Flat*.8*abs(sin(S*(1.6+2*r3)+r1*30));k=float2(k.x*c-k.y*s,k.x*s+k.y*c);return at+(ResolvedView.ViewRight*k.x+ResolvedView.ViewUp*k.y)*Want-P;", 3, "UV Flat " + FLAKEPINS, more, "WORLD_POSITION_OFFSET")
i = handed(m, FLAKE + "float q=Half/Want;return float2(Thick*q*q*smoothstep(Near,Near*3,Far)*(1-smoothstep(Box.x*.34,Box.x*.5,flat)),step(1-Live,r3)*(.4+.6*sin(S*(3+5*r1)+r2*40)));", 2, FLAKEPINS + " Near Thick Live", more)
put(m, "return saturate(K.x*smoothstep(1,.25,length(UV*2-1)));", 1, "UV", more, "OPACITY", K=i)
put(m, "return Tint*(Glow+Flash)+float3(7,1.7,.22)*max(0,K.y);", 3, "Tint Glow Flash", more, "EMISSIVE_COLOR", K=i); prop(m, *const(m, .8), "ROUGHNESS"); finish(m, more, False)

# ---- dust -----------------------------------------------------------------------------------------
# A speck is a fraction of a millimetre, so it shows only where a strong beam crosses dark air. Beam0 to 2: place and reach; Way0 to 2: direction and
# the cosine of its edge. It adds light and never takes any, so there are no dark dots either. Open is what is left of it outside a beam.
DUST = """float r1=frac(B.y*37.1+A.x*3.7),r2=frac(B.y*91.7+A.y*5.3);float a=S*(.12+.2*r1)+B.y*60;float3 w=float3(sin(a)+.6*sin(a*2.7+1),cos(a*.83)+.6*sin(a*2.1),sin(a*.61+2))*Sway;
float3 at=Eye+(frac(float3(A.xy,B.x)+frac(Drift.xyz/Box.xyz*S*(.5+r2))-Eye/Box.xyz)-.5)*Box.xyz+w;float Half=Size*.5*(.5+1.5*r1*r1*r1);""" + WIDE
RAYS = "float lit=Open;" + "".join("{float3 d=at-Beam#.xyz;float n=max(1,length(d));lit+=Beam#.w>0?smoothstep(Way#.w,lerp(Way#.w,1,.35),dot(d/n,Way#.xyz))*saturate(1-n/Beam#.w)*smoothstep(8,40,n):0;}".replace("#", str(k)) for k in range(3))
DUSTPINS = "P Eye A B S Box Drift Sway Size Pixel Lens"
m, more = begin("M_Dust", True); more.update(Box=(620, 620, 420, 0), Drift=(5, 2, -1.2, 0), Sway=7, Size=.07, Pixel=.0012, Lens=(0, 0, 0, 0), Near=40, Thick=5, Open=.02, Tint=(.80, .76, .68), **{k + str(n): (0, 0, 0, 0) for k in ("Beam", "Way") for n in range(3)})
put(m, DUST + "float2 k=UV*2-1;return at+(ResolvedView.ViewRight*k.x+ResolvedView.ViewUp*k.y)*Want-P;", 3, "UV " + DUSTPINS, more, "WORLD_POSITION_OFFSET")
i = handed(m, DUST + RAYS + "float q=Half/Want;return min(.5,Thick*q*q*min(lit,1.5)*(.55+.45*sin(S*(.7+1.6*r2)+B.y*90)))*smoothstep(Near,Near*1.6,Far)*(1-smoothstep(Box.x*.34,Box.x*.5,Far));", 1, DUSTPINS + " Near Thick Open Beam0 Beam1 Beam2 Way0 Way1 Way2", more)
put(m, "float r=length(UV*2-1);return saturate(K*exp(-r*r*3.2)*step(r,1));", 1, "UV", more, "OPACITY", K=i); finish(m, more, False)

# ---- what drifts over the ground: blown snow, spray off the cobbles, ash --------------------------
DRIFT = ROOF + """float r1=frac(B.y*37.1+A.x*3.7),r2=frac(B.y*91.7+A.y*5.3);float3 V=float3(Wind.xy*(.7+.6*r1),0);float3 at=Eye;at.xy+=(frac(A.xy+frac(V.xy/Box.xy*S)-Eye.xy/Box.xy)-.5)*Box.xy;
float a=top.At(Roofs,at.xy),b=top.At(Roofs,at.xy+normalize(Wind.xy+.001)*90);float High=Tall*(.5+.9*r2),Wide=Long*(.6+.8*r1);at.z=a+High*.75;float flat=length(at.xy-Eye.xy);bool dry=abs(a-b)>70||a<Eye.z-1500||a>Eye.z+40||flat>Box.x*.5;float Far=max(1,length(at-Eye));float3 X=normalize(cross(float3(0,0,1),Eye-at));"""
DRIFTPINS = "P Eye A B S Box Wind Long Tall Roofs"
m, more = begin("M_Drift"); more.update(Box=(3600, 3600, 1, 0), Wind=(420, 170, 0, 0), Long=190, Tall=26, Thick=.25, Flash=0, Glow=0, Tint=(.84, .89, .95))
put(m, DRIFT + "if(dry)" + GONE + "return at+X*(UV.x*2-1)*Wide+float3(0,0,(1-UV.y*2)*High)-P;", 3, "UV " + DRIFTPINS, more, "WORLD_POSITION_OFFSET")
i = handed(m, DRIFT + "return float3(Thick*(.5+.5*sin(S*(.25+.4*r1)+r2*40)*sin(S*.17+r1*20))*smoothstep(90,420,Far)*(1-smoothstep(Box.x*.34,Box.x*.5,flat)),B.y*17+r1,dot(X,normalize(V)));", 3, DRIFTPINS + " Thick", more)
fade = node(m, ue.MaterialExpressionDepthFade, fade_distance_default=22)
wire(custom(m, """float2 q=UV*2-1;float run=S*.55*K.z;float a=Noise.SampleLevel(NoiseSampler,float2(UV.x*.55-run*.5,UV.y*.16)+K.y,1).r,b=Noise.SampleLevel(NoiseSampler,float2(UV.x*1.4-run,UV.y*.35)+K.y*1.7,1).g;
float e=saturate(1-q.x*q.x)*smoothstep(-1,.5,q.y)*smoothstep(1,.8,q.y);return saturate(K.x)*e*smoothstep(.25,.95,a*.6+b*.7);""", 1, **pins(m, "UV S Noise", more), K=i), "", fade, "Opacity"); prop(m, fade, "", "OPACITY"); finish(m, more)

# ---- steam and smoke ------------------------------------------------------------------------------
# A puff has a round side and a shaded side: the light of the place falls on it from where it comes from.
PUFF = """float age=frac(S*Rate*(.7+.6*frac(B.y*3.7))+B.x);float a1=B.y*50+age*(1+2*frac(B.y*9.7));float wide=Spread*(.3+age*1.7);float3 at=P+float3(cos(a1),sin(a1),0)*A.x*wide+float3(Drift.xy*age*age,Height*(1-pow(1-age,1.6))*(.55+.6*A.y));
at.xy+=float2(sin(S*.9+B.y*30+age*6),cos(S*.7+B.y*21+age*5))*.16*Spread*age;float R=Size*(.5+.8*frac(B.y*7.7))*(.45+age*1.9);float s,c;sincos(B.y*40+age*(B.y>.5?1.6:-1.6),s,c);"""
PUFFPINS = "P A B S Rate Spread Drift Height Size"
m, more = begin("M_Vapour", light=LIGHT.TLM_VOLUMETRIC_DIRECTIONAL); m.set_editor_property("tangent_space_normal", False)
more.update(Rate=.16, Spread=26, Drift=(46, 20, 0, 0), Height=300, Size=30, Thick=.3, Flash=0, Glow=0, Tint=(.70, .73, .76))
put(m, PUFF + "float2 k=UV*2-1;k=float2(k.x*c-k.y*s,k.x*s+k.y*c);return at+(ResolvedView.ViewRight*k.x+ResolvedView.ViewUp*k.y)*R-P;", 3, "UV " + PUFFPINS, more, "WORLD_POSITION_OFFSET")
i = handed(m, PUFF + "return float3(age,s,c);", 3, PUFFPINS, more)
LOOK = "float age=K.x;float2 q=UV*2-1;float r=length(q);float2 o=B.y*float2(5.3,8.1);float w=Noise.SampleLevel(NoiseSampler,UV*.38+o+age*.16,1).r,d=Noise.SampleLevel(NoiseSampler,UV*.72+o.yx+(w-.5)*.45-age*.2,1).g;"
fade = node(m, ue.MaterialExpressionDepthFade, fade_distance_default=34)
wire(custom(m, LOOK + "return Thick*smoothstep(.12+age*.28,.95,(1-r)*(.5+1.1*d))*smoothstep(0,.1,age)*pow(saturate(1-age),1.3)*smoothstep(50,200,Depth);", 1, **pins(m, "UV B Noise Thick Depth", more), K=i), "", fade, "Opacity"); prop(m, fade, "", "OPACITY")
put(m, LOOK + "float2 k=float2(q.x*K.z-q.y*K.y,q.x*K.y+q.y*K.z)+(d-.5)*.9;float z=sqrt(saturate(1-dot(k,k)*.8));return normalize(ResolvedView.ViewRight*k.x+ResolvedView.ViewUp*k.y-ResolvedView.ViewForward*(z+.15));", 3, "UV B Noise", more, "NORMAL", K=i)
prop(m, *const(m, 1), "ROUGHNESS"); finish(m, more)

# Breath in the cold. Puffs holds 48 of them, moved by the game: place and radius; and how thick, seed.
BREATH = "int id=int(A.x*48);float4 e=Puffs.Load(int3(id,0,0)),w=Puffs.Load(int3(id,1,0));float s,c;sincos(w.y*40+w.z*(w.y>.5?1.1:-1.1),s,c);"
m, more = begin("M_Breath", light=LIGHT.TLM_VOLUMETRIC_DIRECTIONAL); m.set_editor_property("tangent_space_normal", False); more.update(Flash=0, Glow=0, Tint=(.78, .82, .87))
put(m, BREATH + "if(w.x<=0)" + GONE + "float2 k=UV*2-1;k=float2(k.x*c-k.y*s,k.x*s+k.y*c);return e.xyz+(ResolvedView.ViewRight*k.x+ResolvedView.ViewUp*k.y)*e.w-P;", 3, "UV P Eye A Puffs", more, "WORLD_POSITION_OFFSET")
i = handed(m, BREATH + "return float4(w.x,w.y,s,c);", 4, "A Puffs", more)
SOFT = "float2 q=UV*2-1;float r=length(q);float2 o=K.y*float2(5.3,8.1);float w=Noise.SampleLevel(NoiseSampler,UV*.22+o,1).r,d=Noise.SampleLevel(NoiseSampler,UV*.42+o.yx+(w-.5)*.4,1).g;"
fade = node(m, ue.MaterialExpressionDepthFade, fade_distance_default=6)
wire(custom(m, SOFT + "return saturate(K.x*smoothstep(.05,.9,(1-r)*(.6+.9*d))*smoothstep(18,45,Depth));", 1, **pins(m, "UV Noise Depth", more), K=i), "", fade, "Opacity"); prop(m, fade, "", "OPACITY")
put(m, SOFT + "float2 k=float2(q.x*K.w-q.y*K.z,q.x*K.z+q.y*K.w)+(d-.5)*.7;float z=sqrt(saturate(1-dot(k,k)*.8));return normalize(ResolvedView.ViewRight*k.x+ResolvedView.ViewUp*k.y-ResolvedView.ViewForward*(z+.15));", 3, "UV Noise", more, "NORMAL", K=i)
prop(m, *const(m, 1), "ROUGHNESS"); finish(m, more)

# ---- the night sky of Blackridge, Pinewood and the city -------------------------------------------
# The same picture as M_Sky. Lightning lights the cloud where it strikes and less and less away from it, and the lamps of a town light the cloud low over the roofs.
if LIB.does_asset_exist(BASE + "/M_Night"): LIB.delete_asset(BASE + "/M_Night")
m = must(LIB.duplicate_asset(NIGHT + "M_Sky", BASE + "/M_Night"), "M_Night"); EDIT.delete_all_material_expressions(m)
pic = node(m, ue.MaterialExpressionTextureObjectParameter, parameter_name="Picture", texture=LIB.load_asset("/Game/Night/Surface/T_sky_storm"), sampler_type=LINEAR)
prop(m, custom(m, """float s,c;sincos(Angle*PI/180,s,c);float3 d=-V,r=float3(d.x*c-d.y*s,d.x*s+d.y*c,d.z),W=float3(.2126,.7152,.0722);float3 C=Picture.SampleLevel(PictureSampler,r,0).rgb,M=Picture.SampleLevel(PictureSampler,r,6).rgb;
float mean=max(dot(M,W),1e-6),k=saturate(.55*dot(C,W)/mean);float near_=.22+2.6*exp((dot(d,normalize(Way+1e-4))-1)*9);return C*(Tint*Level+Flash*near_)+City.rgb*mean*Level*(.3+k)*exp(-abs(d.z)*City.w);""", 3,
    V=(node(m, ue.MaterialExpressionCameraVectorWS), ""), Picture=(pic, ""), Angle=scalar(m, "Angle", 209.2), Tint=vector(m, "Tint", (1, 1, 1, 1)), Level=scalar(m, "Level", .013), Flash=scalar(m, "Flash", 0), Way=vector(m, "Way", (1, 0, .3, 0)), City=(node(m, ue.MaterialExpressionVectorParameter, parameter_name="City", default_value=ue.LinearColor(.5, .36, .22, 9)), "RGBA")), "", "EMISSIVE_COLOR"); LIB.save_loaded_asset(m); ue.log("AIR M_Night")

# ---- low cloud round a tower ------------------------------------------------------------------------
# A ring inside the volume fog: nothing within Gap of the walls (Mid and Half: the tower's ground plan), thick further out. Under is the light of the city below.
m = fresh("M_Cloud", material_domain=ue.MaterialDomain.MD_VOLUME, blend_mode=BLEND.BLEND_ADDITIVE); more = dict(Mid=(0, 200, 0, 0), Half=(2000, 900, 0, 0), Gap=700, Low=5150, High=7000, Thick=.0011, Under=(.10, .085, .07), Flash=0, Tint=(.80, .84, .90))
CLOUDS = """struct FN{float H(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}float V(float3 p){float3 c=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(lerp(H(c),H(c+float3(1,0,0)),f.x),lerp(H(c+float3(0,1,0)),H(c+float3(1,1,0)),f.x),f.y),lerp(lerp(H(c+float3(0,0,1)),H(c+float3(1,0,1)),f.x),lerp(H(c+float3(0,1,1)),H(c+1),f.x),f.y),f.z);}} n;
float3 q=P+float3(210,92,6)*fmod(S,3000);float b=n.V(q/float3(2300,2300,800))*.56+n.V(q/float3(820,820,420)+5)*.28+n.V(q/float3(300,300,210)+9)*.16;float2 d=max(abs(P.xy-Mid.xy)-Half.xy,0);
float k=smoothstep(.40,.66,b)*smoothstep(Gap,Gap*2.6,length(d))*smoothstep(Low,Low+700,P.z)*(1-smoothstep(High-900,High,P.z))*Thick;"""
put(m, CLOUDS + "return k;", 1, "P S Mid Half Gap Low High Thick", more, "SUBSURFACE_COLOR"); put(m, CLOUDS + "return k*(Under*(1-.6*saturate((P.z-Low)/max(1,High-Low)))+Tint*Flash);", 3, "P S Mid Half Gap Low High Thick Under Tint Flash", more, "EMISSIVE_COLOR"); finish(m, more, False)
ue.log("AIR DONE"); print("AIR DONE")
