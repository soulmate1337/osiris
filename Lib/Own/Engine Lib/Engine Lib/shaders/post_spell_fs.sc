$input v_texcoord0, v_color0, v_world, v_now, v_old

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);
SAMPLER2D(s_pColor, 1);
SAMPLER2D(s_spellAtlas, 2);
uniform vec4 u_spell[2]; // aim, time, refraction; direction to the sun
uniform vec4 u_pTone[3];

float wisps(vec2 p, float frame)
{
	// 48x48 texel tiles, stay between texel centers even at the edge.
	vec2 cell = vec2(mod(frame,4.0),mod(floor(frame*.25),4.0));
	vec2 uv = (cell + (clamp(p*.5+.5,0.0,1.0)*47.0+.5)/48.0)*.25;
	return texture2DLod(s_spellAtlas,uv,0.0).x;
}

float hash(vec2 p)
{
	vec3 q = fract(p.xyx*.1031);
	q += dot(q,q.yzx+33.33);
	return fract((q.x+q.y)*q.z);
}

float vnoise(vec2 p)
{
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f*f*(3.0-2.0*f);
	return mix(mix(hash(i),hash(i+vec2(1.0,0.0)),f.x),mix(hash(i+vec2(0.0,1.0)),hash(i+vec2(1.0,1.0)),f.x),f.y);
}

float fbm(vec2 p)
{
	return .54*vnoise(p) + .29*vnoise(p*2.13+7.1) + .17*vnoise(p*4.41+3.7);
}

// 0 on the lines between cells.
float cracks(vec2 p)
{
	vec2 i = floor(p);
	vec2 f = fract(p);
	float a = 8.0;
	float b = 8.0;
	for (int y = -1; y <= 1; y++)
		for (int x = -1; x <= 1; x++)
		{
			vec2 g = vec2(float(x),float(y));
			vec2 o = g + vec2(hash(i+g),hash(i+g+17.0)) - f;
			float d = dot(o,o);
			if (d < a) { b = a; a = d; }
			else b = min(b,d);
		}
	return sqrt(b)-sqrt(a);
}

float band(float x, float width)
{
	return 1.0-smoothstep(width*.25,width,abs(x));
}

// Frozen ground: a rim that creeps outwards in tongues, white rime, cracks in the clear parts.
vec4 rime(vec3 w, vec2 p, float t, float seed)
{
	vec2 q = w.xz + seed;
	float grain = fbm(q*3.1);
	float front = .1+1.0*(1.0-pow(1.0-min(1.0,t*1.6),3.0));
	float edge = length(p) + .42*(fbm(q*1.15)-.5) + .16*(grain-.5);
	float on = 1.0-smoothstep(front-.09,front,edge);
	float feather = 1.0-smoothstep(0.0,.11,cracks(q*2.3+.35*grain));
	float fine = 1.0-smoothstep(0.0,.16,cracks(q*7.0));
	float white = clamp(.25+.75*smoothstep(.3,.75,grain) + .5*feather + .25*fine,0.0,1.0);
	float glint = step(.985,hash(floor(q*46.0))) * (.5+.5*sin(u_spell[0].z*5.0+40.0*hash(floor(q*46.0)+3.0)));
	vec3 c = mix(vec3(.3,.43,.52),vec3(.8,.87,.92),white) + .5*glint + .1*band(edge-front+.06,.07);
	return vec4(c,on*(.25+.6*white*white)*(1.0-.45*smoothstep(.4,1.0,length(p))));
}

// Burnt ground: black in the middle, frayed, veins that go on glowing for a while.
vec4 scorch(vec3 w, vec2 p, float t, float seed)
{
	vec2 q = w.xz + seed;
	float grain = fbm(q*2.7);
	float edge = length(p) + .55*(fbm(q*1.3)-.5) + .2*(grain-.5);
	float on = 1.0-smoothstep(.35,.85,edge);
	float veins = (1.0-smoothstep(0.0,.12,cracks(q*3.4+.4*grain))) * smoothstep(.35,.7,fbm(q*2.1+9.0)+.35-.5*edge);
	float hot = on*veins*(1.0-smoothstep(.1,.95,t))*(.8+.2*sin(u_spell[0].z*13.0+20.0*grain));
	return vec4(vec3(.035,.03,.028)*on + vec3(2.3,.62,.09)*hot,on*(.62+.25*grain));
}

// Radial fissures and a bright vent open in step with the column (SpellDraw.h).
vec4 torn(vec3 w, vec2 p, float t, float seed, float front)
{
	vec2 q = w.xz + seed;
	float d = length(p);
	float rough = fbm(q*1.7);
	float a = atan2(p.y,p.x+.00001) + seed + .9*(rough-.5) + .35*(vnoise(q*4.3)-.5);
	float sector = a*11.0/6.283185;
	float index = mod(floor(sector+.5)+22.0,11.0);
	float reach = .5+.5*hash(vec2(index,floor(seed*9.0)));
	float off = abs(fract(sector+.5)-.5)*6.283185/11.0*d;
	float open = front*reach;
	float wide = .034*(1.0-smoothstep(.2,1.0,d/max(open,.02)))+.0001;
	float fissure = d < open ? 1.0-smoothstep(wide*.55,wide,off) : 0.0;
	float halo = d < open ? exp(-off*17.0)*(1.0-d/open) : 0.0;
	float net = (1.0-smoothstep(.02,.1,cracks(q*1.5+.4*rough)))*(1.0-smoothstep(.45,.62,d+.2*(rough-.5)))*step(d,front);
	float pool = 1.0-smoothstep(.11,.17,d+.12*(rough-.5));
	float hot = max(max(fissure,.8*net),pool*smoothstep(.0,.28,front))*(1.0-smoothstep(.5,1.0,t+.25*d));
	hot *= .8+.35*vnoise(q*3.0-u_spell[0].z*1.6);
	vec3 lava = mix(vec3(1.2,.004,.03),vec3(2.2,.105,.12),smoothstep(.45,.95,hot))*smoothstep(.05,.4,hot);
	float burnt = .79*(1.0-smoothstep(.3,.86,d+.35*(rough-.5)))*front;
	float cover = clamp(max(burnt,smoothstep(.05,.4,hot)),0.0,.95);
	vec3 light = vec3(.86,.011,.036)*halo*(1.0-smoothstep(.4,.95,t));
	return vec4(vec3(.045,.018,.024)*burnt*(1.0-hot) + lava + light,cover);
}

// Each 30 degree sector runs from a primary arm to a narrower, interleaved arm.
vec4 snowflake(vec2 p, float t, float power)
{
	float d = length(p);
	float aa = clamp(fwidth(d)*.7,.001,.012);
	if (d > 1.0) return vec4_splat(0.0);
	// The flake keeps a clear gap to its frame.
	vec2 q = abs(p)*1.04;
	if (q.y > .5773503*q.x)
		q = vec2(dot(q,vec2(.5,.8660254)),abs(dot(q,vec2(.8660254,-.5))));
	float x = q.x, y = q.y;
	float shaft = y*.66+abs(x-.815)*.36-.039;
	shaft = min(shaft,max(y-.029+.018*x,x-.82));
	float fork = x-.64*y;
	float branches = min(max(abs(fork-.35)-.019,y+.36*x-.435),
		max(abs(fork-.53)-.017,y+.42*x-.475));
	branches = min(branches,max(abs(fork-.69)-.012,y+.42*x-.445));
	float facet = abs(.52*abs(x-.265)+y-.092)-.014;
	float u = .8660254*x+.5*y, v = .5*x-.8660254*y;
	float ridge = abs(u-.228)-.012;
	float spoke = max(max(v-.015,.22-u),u-.78);
	spoke = min(spoke,abs(v+.49*abs(u-.777)-.053)-.01);
	spoke = min(spoke,max(abs(u-.72*v-.57)-.012,v+.26*u-.32));
	float stroke = min(min(shaft,branches),min(facet,ridge));
	// Two continuous polygonal rails leave a gap between the tips and the boundary.
	float rim = max(.991445*x+.130526*y,.92388*x+.382683*y)/1.04;
	float edge = min(abs(rim-.964)-.026,abs(rim-.913)-.008);
	edge = min(edge,min(y,v)+abs(rim-.938)-.034);
	float ink = 1.0-smoothstep(-aa,aa,stroke);
	float fine = 1.0-smoothstep(-aa,aa,spoke);
	float outline = 1.0-smoothstep(-aa,aa,edge);
	float halo = exp(-max(0.0,min(min(stroke,spoke),edge))*62.0);
	float reveal = 1.0-smoothstep(.0,.09,d-45.0*t);
	float strength = power*reveal*(1.0-smoothstep(.997,1.0,d));
	// The draught along the ground, with the wisps of SpellDraw.h: long streaks that run inwards in a spiral.
	// Noise over the direction, not the angle, has no seam and never repeats on each arm.
	float mist = 0.0;
	if (t < .26)
	{
		float lead = 1.0-pow(clamp(t/.1,0.0,1.0),2.0);
		float trail = 1.0-pow(clamp((t-.12)/.12,0.0,1.0),2.0);
		float reach = log(d+.05);
		float turn = .8*reach;
		vec2 dir = p/max(d,.001);
		vec2 ray = vec2(dot(dir,vec2(cos(turn),-sin(turn))),dot(dir,vec2(sin(turn),cos(turn))));
		float run = 1.5*reach+26.0*t;
		float drift = fbm(ray*4.2+run*vec2(.8,.5));
		float streaks = fbm(ray*10.0+run*vec2(1.1,-.7)+drift*1.6);
		mist = smoothstep(.34,.7,.4*drift+.6*streaks)*smoothstep(lead-.05,lead+.22,d+.05)*(1.0-smoothstep(trail-.35,trail,d));
		mist *= smoothstep(0.0,.03,t)*(1.0-smoothstep(.88,.95,d));
	}
	vec3 ice = mix(vec3(.065,.4,.85),vec3(.55,.93,1.1),smoothstep(-.004,.013,-stroke));
	vec3 light = mix(vec3(.12,.56,.94)*fine,ice,ink)*.75 + vec3(.025,.12,.23)*halo;
	light += vec3(.28,.65,.95)*outline + vec3(.31,.59,.79)*mist;
	float coverage = max(max(ink,.76*fine),outline)*.72+.1*halo+.4*mist;
	return vec4(light*strength,min(.9,coverage*strength));
}

// Circle under the caster while a spell charges: two rings, turning rays between them.
float rune(vec2 p, float t, float time)
{
	float d = length(p);
	float a = atan2(p.y,p.x+.00001);
	float rays = smoothstep(.55,.95,cos(a*6.0+time*1.3)) * (1.0-smoothstep(.1,.13,abs(d-.77)));
	float marks = smoothstep(.2,.8,cos(a*18.0-time*2.1)) * band(d-.8,.05);
	float inner = band(d-mix(1.1,.38,t),.05);
	return (band(d-.94,.045) + .8*band(d-.66,.035) + .55*rays + .7*marks + .8*inner) * smoothstep(0.0,.25,t);
}

void main()
{
	vec2 uv = gl_FragCoord.xy*u_pCam[4].zw;
	vec3 scene = viewPos(uv,texture2DLod(s_pDepth,uv,0.0).x);
	vec2 p = v_texcoord0;
	float layer = v_now.x;
	float phase = v_now.y;
	float t = v_now.z;
	float school = v_now.w;
	float r = v_old.x;
	float z = v_old.z;
	vec3 tint = v_color0.xyz;
	float clearAim = smoothstep(9.0,38.0,length((uv-u_spell[0].xy)*u_pCam[4].xy));
	float power = v_color0.a * fogFactor(vec3(0.0,0.0,z)) * mix(.5,1.0,clearAim);
	float d = length(p);
	if (power < .002 || d > 1.0) discard;

	if (layer < -1.0)
	{
		vec3 surface = worldPos(scene);
		vec3 delta = v_world-surface;
		vec3 n = normalize(cross(dFdy(surface),dFdx(surface)) + vec3(0.0,.000001,0.0));
		if (dot(n,worldPos(vec3(0.0,0.0,0.0))-surface) < 0.0) n = -n;
		if (layer == -6.0)
		{
			if (school == 2.0)
			{
				float floorMask = smoothstep(.5,.78,n.y)*(1.0-smoothstep(.6,1.8,abs(delta.y-.16)));
				gl_FragColor = snowflake(delta.xz/r,t,power*floorMask);
				return;
			}
			// Keep the rotating rune on the ground and off the caster.
			float ground = smoothstep(.45,.7,n.y)*(1.0-smoothstep(.36,.68,abs(delta.y)));
			float ink = rune(delta.xz/r,t,u_spell[0].z)*ground*power;
			gl_FragColor = vec4(tint*ink + vec3(.32,.13,.048)*ink*ink,min(.88,.77*ink));
			return;
		}
		float dist = length(delta);
		float light = max(0.0,1.0-dist/(r*1.95));
		float diffuse = max(0.0,dot(n,delta)/max(dist,.001));
		float gain = light*light*(.08+.7*diffuse)*(1.0-smoothstep(.76,1.0,d));
		float cover = 0.0;
		bool real = school == 1.0 || school == 2.0;
		if (school == 1.0)
		{
			// The flash first, then the restless light of the fire.
			gain *= .82+.3*vnoise(vec2(u_spell[0].z*17.0,v_old.y));
			if (phase >= 3.0) gain *= .7+1.3*exp(-9.0*t);
		}
		if (phase == 6.0)
		{
			vec4 mark = n.y > .4 ? torn(surface,delta.xz/r,t,v_old.y,tint.x) : vec4_splat(0.0);
			mark *= smoothstep(.4,.62,n.y)*(1.0-smoothstep(.5,1.0,abs(delta.y-.16)))*min(1.0,power);
			gain *= .38+.74*exp(-abs(t-.022)*24.0);
			gl_FragColor = vec4(mark.xyz + vec3(1.9,.015,.045)*gain*power*(1.0-.6*mark.w)*.8,min(.95,mark.w+.12*gain*power));
			return;
		}
		if (n.y > .48 && abs(delta.y) < .95*r)
		{
			// The mark on the ground covers it, or a bright ground would swallow the color.
			vec2 local = delta.xz/r;
			// On the ground only, not on the heads of those who stand there.
			if (real && phase != 1.0 && phase != 2.0 && abs(delta.y-(phase == 0.0 ? 0.0 : phase == 3.0 ? .55*r : .16)) < .4+.12*r)
			{
				float grow = phase == 0.0 ? .55*t : phase == 5.0 ? .5+.5*t : t;
				vec4 mark = school == 1.0 ? scorch(surface,local*(phase == 0.0 ? 1.25 : 1.0),phase == 0.0 ? .3 : t,v_old.y)
					: rime(surface,local,grow,v_old.y);
				float show = phase == 0.0 ? smoothstep(0.0,.5,t) : phase == 5.0 ? smoothstep(0.0,.15,t)*(1.0-smoothstep(.7,1.0,t))
					: smoothstep(0.0,.06,t)*(1.0-smoothstep(.62,1.0,t));
				show *= smoothstep(.48,.7,n.y)*fogFactor(vec3(0.0,0.0,z));
				vec3 day = school == 2.0 ? u_pTone[0].xyz*.72+u_pTone[2].xyz*.4 : vec3_splat(1.0);
				gl_FragColor = vec4(mark.xyz*day*(school == 2.0 ? mark.w : 1.0)*show + tint*gain*power*(school == 2.0 ? .35 : 1.0),min(.93,mark.w*show+.1*gain*power));
				return;
			}
			if (real) cover = 0.0;
			else if (phase == 0.0) cover = rune(local,t,u_spell[0].z);
			else if (phase >= 3.0)
			{
				float a = atan2(local.y,local.x+.00001) + t;
				float ring = length(local) - .95*(1.0-pow(1.0-t,4.0));
				cover = band(ring,.07) + .6*band(ring+.13,.035)*smoothstep(-.4,.4,cos(a*12.0));
			}
		}
		gl_FragColor = vec4(tint*(gain+.75*cover)*power,min(.75,(.3*gain+.6*cover)*power));
		return;
	}

	// Soft depth intersection for particles. Do not bend silhouettes in front of the spell.
	// Casters and targets stand in the middle of it: the glow still shows on them, but weaker.
	float open = smoothstep(-.04,.12,scene.z-z);
	power *= max(open,.42*(1.0-smoothstep(.7,1.5,z-scene.z)));
	if (power < .002) discard;
	if (layer >= 0.0)
	{
		float shape = d*d;
		float spark = 1.0-smoothstep(.08,1.0,shape);
		gl_FragColor = vec4((1.25*tint+.22*spark)*power*spark,0.0);
		return;
	}

	bool charging = phase == 0.0;
	bool flight = phase == 2.0;
	if (school == 1.0 || school == 2.0)
	{
		// Only the air: the blast wave that runs through it, and heat that makes it shimmer.
		float ring = band(d-(.1+.9*(1.0-pow(1.0-min(1.0,t*3.2),2.0))),.13)*(1.0-smoothstep(.12,.34,t))*(phase >= 3.0 ? 1.0 : 0.0);
		float boil = school == 1.0 ? (vnoise(vec2(p.x*7.0,p.y*6.0-u_spell[0].z*5.0)+v_old.y)-.5)*(1.0-d*d) : 0.0;
		float push = (1.5*ring+.75*boil)*min(1.0,power)*open*clearAim*u_spell[0].w;
		vec2 to = uv + (vec2(p.x,-p.y)/max(d,.12)*ring*10.0 + vec2(boil,-boil)*9.0)*min(1.0,power)*open*clearAim*u_spell[0].w*u_pCam[4].zw;
		float keep = clamp(6.0*abs(push),0.0,.96);
		if (viewPos(to,texture2DLod(s_pDepth,to,0.0).x).z < z-.04) keep = 0.0;
		gl_FragColor = vec4(texture2DLod(s_pColor,to,0.0).xyz*keep,keep);
		return;
	}

	float wave = charging ? .84-.68*t : flight ? .54 : .12+.83*(1.0-(1.0-t)*(1.0-t));
	float angle = atan2(p.y,p.x+.00001)+v_old.y;
	float contour = d;
	if (school == 10.0)
		contour += .03*sin(7.0*angle-t*8.0) + .015*sin(15.0*angle+9.0*t);
	if (school == 8.0)
		contour *= cos(mod(angle+.523599,1.047198)-.523599)/.9;
	float edge = band(contour-wave,.055);
	float frame = u_spell[0].z*19.0 + v_old.y;
	vec2 at = p / (charging ? .68-.35*t : flight ? .85 : .55+.38*t);
	float smoke = mix(wisps(at,floor(frame)),wisps(at,floor(frame)+1.0),fract(frame));
	float glow = smoke*.95 + edge*(flight ? .07 : .25);
	if (school == 8.0) glow *= phase == 4.0 ? .43 : .86;
	if (school == 5.0 || school == 10.0)
		glow += .3*max(0.0,sin(angle*3.0+d*13.0-t*7.0))*(1.0-d)*d*3.0;
	if (school == 7.0 || school == 6.0)
		glow += .52*band(d-wave*.58,.039)*smoothstep(-.35,.2,sin(angle*3.0+t*9.0));
	if (school == 4.0 || school == 9.0)
		glow += .62*band(min(abs(p.x),abs(p.y)),.035)*(1.0-smoothstep(.0,.68,d));
	if (school == 8.0 || school == 3.0)
	{
		float a = atan2(p.y,p.x+.00001)+u_spell[0].z;
		glow += band(d-wave*.8,.026)*max(0.0,cos(a*6.0))*.44;
	}
	float bend = (band(d-wave,.115) + (smoke-.25)*.6*(1.0-d))*power*open*clearAim*u_spell[0].w;
	vec2 shift = vec2(p.x,-p.y)/max(d,.12) * (charging ? -1.0 : 1.0);
	vec2 tap = uv + shift * (9.0*bend) * u_pCam[4].zw;
	float opacity = min(.78,abs(bend));
	if (viewPos(tap,texture2DLod(s_pDepth,tap,0.0).x).z < z-.04) opacity = 0.0;
	vec3 refracted = texture2DLod(s_pColor,tap,0.0).xyz;
	// Takes some of the light behind it away, so the color holds in front of a sunlit ground.
	float shade = power*(school == 5.0 ? .6*smoke : .42*smoke+.25*edge);
	gl_FragColor = vec4(tint*glow*power + refracted*opacity,min(1.0,opacity+shade));
}
