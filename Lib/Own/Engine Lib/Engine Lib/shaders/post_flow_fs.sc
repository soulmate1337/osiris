$input v_texcoord0, v_color0, v_now, v_old

#include "post_common.sh"

// Fire, smoke and mist out of the simulation (Tools/SpellSim), and the streaks of sparks.
// The book holds sqrt of light and temperature on pages 0-2, sunlight on the smoke and opacity on 3-5.

SAMPLER2D(s_pDepth, 0);
SAMPLER2DARRAY(s_spellBook, 3);
uniform vec4 u_spell[2]; // aim, time, refraction; direction to the sun
uniform vec4 u_pTone[3];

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

float fbm(vec2 p) { return .6*vnoise(p) + .28*vnoise(p*2.13+7.1) + .12*vnoise(p*4.41+3.7); }

// Red palette for the smoke-free lava projectile.
vec4 painted(float v)
{
	vec3 c = mix(vec3(.64,.002,.025),vec3(1.7,.012,.055),smoothstep(.04,.52,v));
	c += vec3(.5,.19,.16)*smoothstep(.62,1.15,v);
	return vec4(c,smoothstep(0.0,.24,v));
}

// Thin, rising sheets of molten glass. Keep the centre transparent and concentrate
// the light along the folds so that a target remains visible through the column.
vec4 column(vec2 p, float height, float gone, float seed, float time, float power)
{
	float y = .5+.5*p.y;
	float h = y*height;
	float flow = h-time*7.5;
	float x = p.x + .042*sin(2.2*h-time*6.0+seed);
	float bend = fbm(vec2(x*3.1+seed,flow*.6))-.5;
	x += .21*bend;
	float radius = .54+.26*exp(-y*11.0)+.1*y+.06*sin(h*2.7-time*7.0);
	float side = abs(x)/radius;
	float n = fbm(vec2(x*8.0+seed,flow*.82));
	float fine = fbm(vec2(x*25.0+2.7*n-seed,flow*1.65));
	float rim = side + .32*(n-.5) + .18*(fine-.5);
	float body = (1.0-smoothstep(.72,1.09,rim))*(1.0-smoothstep(.8,1.0,abs(p.x)));
	float crest = y + .24*(n-.5) + .13*(fine-.5);
	body *= (1.0-smoothstep(.75,1.0,crest))*(1.0-smoothstep(.93,1.0,y));
	// The slabs in front do not write depth. Feather the lower edge between them.
	body *= smoothstep(0.0,.22+.46*fine,h);
	body *= 1.0-smoothstep(.0,.54,gone*1.65+.55*(.5-fine)-.48*y);
	float vein = 1.0-smoothstep(.0,.095,abs(n+.24*(fine-.5)-.55));
	float thread = smoothstep(.56,.83,fine);
	float stria = vnoise(vec2(x*56.0+4.0*n+2.0*fine,flow*2.35));
	float heat = .15+.21*n+.35*thread+.62*vein*(.27+fine)+.31*smoothstep(.55,.95,side);
	heat += .45*stria*stria*(.38+vein+.5*thread);
	float alpha = body*min(1.0,power)*(.23+.32*heat);
	vec3 light = vec3(.95,.002,.028)*heat + vec3(.86,.053,.088)*heat*heat;
	light += vec3(.52,.46,.39)*smoothstep(.93,1.34,heat);
	light += vec3(.44,.015,.03)*exp(-h*1.35);
	return vec4(light*body*min(1.1,power),alpha);
}

void main()
{
	vec2 uv = gl_FragCoord.xy*u_pCam[4].zw;
	float z = v_old.z;
	float behind = viewPos(uv,texture2DLod(s_pDepth,uv,0.0).x).z;
	if (v_now.x < -4.5)
	{
		float depth = .56*v_old.x*sqrt(max(0.0,1.0-v_texcoord0.x*v_texcoord0.x));
		float power = v_color0.a*fogFactor(vec3(0.0,0.0,z))*smoothstep(-.02,.52,behind-z+depth);
		float aim = smoothstep(9.0,38.0,length((uv-u_spell[0].xy)*u_pCam[4].xy));
		gl_FragColor = column(v_texcoord0,v_now.y,v_now.z,v_now.w,u_spell[0].z,power)*mix(.53,1.0,aim);
		return;
	}
	if (v_now.x < -3.5)
	{
		if (behind < z) discard;
		float across = 1.0-v_texcoord0.x*v_texcoord0.x;
		float along = smoothstep(-1.0,.55,v_texcoord0.y)*(1.0-smoothstep(.75,1.0,v_texcoord0.y));
		gl_FragColor = vec4(v_color0.xyz*(v_color0.a*across*across*along*fogFactor(vec3(0.0,0.0,z))),0.0);
		return;
	}

	float frame = v_now.y;
	float page = v_now.z;
	bool cold = page > 3.5;
	if (cold) page -= 4.0;
	float r = v_old.x;
	vec2 c = vec2(v_texcoord0.x*v_now.w,-v_texcoord0.y)*.5+.5;
	c = clamp(c,.004,.996);
	float first = floor(frame);
	float next = first+1.0;
	if (page == 1.0) next = mod(next,32.0) < .5 ? next-32.0 : next;
	vec2 now = (vec2(mod(first,8.0),floor(first/8.0))+c)*.125;
	vec2 then = (vec2(mod(next,8.0),floor(next/8.0))+c)*.125;
	vec4 a = vec4(mix(texture2DArray(s_spellBook,vec3(now,page)).xy,texture2DArray(s_spellBook,vec3(then,page)).xy,fract(frame)),
		mix(texture2DArray(s_spellBook,vec3(now,page+3.0)).xy,texture2DArray(s_spellBook,vec3(then,page+3.0)).xy,fract(frame)));

	// The cloud is as deep as it is wide: what stands in it sinks in softly.
	float bulge = .3*r*sqrt(max(0.0,1.0-dot(v_texcoord0,v_texcoord0)));
	float open = smoothstep(-.02,.45*r,behind-z+bulge);
	float clearAim = smoothstep(9.0,38.0,length((uv-u_spell[0].xy)*u_pCam[4].xy));
	float power = v_color0.a*open*fogFactor(vec3(0.0,0.0,z))*mix(.5,1.0,clearAim);

	float light = 6.0*a.x*a.x;
	float heat = a.y;
	float lit = a.z/max(a.w,.02);
	vec3 sky = u_pTone[0].xyz;
	vec3 sun = u_pTone[2].xyz;
	if (cold)
	{
		// The fire of the comet becomes freezing air.
		float dense = clamp(a.w+.35*a.x,0.0,1.0);
		vec3 mist = vec3(.6,.72,.8)*sky*(.55+.3*lit) + sun*.32*lit + vec3(.05,.12,.17);
		dense *= min(1.0,.8*power);
		gl_FragColor = vec4(mist*dense,dense);
		return;
	}
	bool pure = v_color0.z < 0.0;
	float cover = pure ? 0.0 : a.w*mix(.3,1.0,v_color0.z)*min(1.0,power);
	vec3 smoke = (vec3(.17,.155,.15)*sky*(.5+.5*lit) + vec3(.3,.26,.22)*sun*lit) * cover;
	// Black body: dark red at the rim, orange in the folds, yellow white only in the hottest core.
	float glow = (1.0-exp(-(page == 1.0 ? .62 : .37)*light))*(.62+.38*smoothstep(.2,1.0,heat))*(.8+.3*lit);
	vec3 body = vec3(1.9,.4,.02)*smoothstep(.02,.6,glow)*(.4+.6*glow);
	body += vec3(.4,.62,.08)*smoothstep(.22,.74,glow) + vec3(.1,.5,.5)*smoothstep(.72,1.02,glow);
	if (pure)
	{
		body = painted(glow).xyz*smoothstep(.02,.53,glow);
		cover = .62*smoothstep(.05,.4,glow)*min(1.0,power);
	}
	gl_FragColor = vec4(smoke + body*min(1.4,power),cover);
}
