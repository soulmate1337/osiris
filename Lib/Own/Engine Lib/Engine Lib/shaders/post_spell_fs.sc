$input v_texcoord0, v_color0, v_world, v_now, v_old

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);
SAMPLER2D(s_pColor, 1);
SAMPLER2D(s_spellAtlas, 2);
uniform vec4 u_spell;

float wisps(vec2 p, float frame)
{
	// 48x48 texel tiles, stay between texel centers even at the edge.
	vec2 cell = vec2(mod(frame,4.0),mod(floor(frame*.25),4.0));
	vec2 uv = (cell + (clamp(p*.5+.5,0.0,1.0)*47.0+.5)/48.0)*.25;
	return texture2DLod(s_spellAtlas,uv,0.0).x;
}

float band(float x, float width)
{
	return 1.0-smoothstep(width*.25,width,abs(x));
}

// Fold the surface into six sectors with diagonal side branches on each spine.
float ice(vec2 p, float t, float seed)
{
	float d = length(p);
	float angle = atan2(p.y,p.x+.00001) + seed;
	float sector = mod(angle+.523599,1.047198)-.523599;
	vec2 q = vec2(cos(sector),abs(sin(sector))) * d;
	float branch = abs(fract((q.x-q.y*.61)*8.0+.5)-.5);
	float crystal = max(band(q.y,.023),band(branch,.11)*(1.0-smoothstep(.03,.23,q.y)));
	float front = .05+.97*(1.0-pow(1.0-t,3.0));
	float edge = d+.04*sin(angle*12.0)+.025*sin(angle*27.0+seed);
	return (1.0-smoothstep(front-.12,front,edge)) * (.13+.54*crystal+.3*band(edge-front+.08,.09));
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
	float clearAim = smoothstep(9.0,38.0,length((uv-u_spell.xy)*u_pCam[4].xy));
	float power = v_color0.a * fogFactor(vec3(0.0,0.0,z)) * mix(.32,1.0,clearAim);
	float d = length(p);
	if (power < .002 || d > 1.0) discard;

	if (layer < -1.0)
	{
		vec3 surface = worldPos(scene);
		vec3 delta = v_world-surface;
		vec3 n = normalize(cross(dFdy(surface),dFdx(surface)) + vec3(0.0,.000001,0.0));
		if (dot(n,worldPos(vec3(0.0,0.0,0.0))-surface) < 0.0) n = -n;
		float dist = length(delta);
		float light = max(0.0,1.0-dist/(r*1.95));
		float diffuse = max(0.0,dot(n,delta)/max(dist,.001));
		float gain = light*light*(.055+.42*diffuse)*(1.0-smoothstep(.76,1.0,d));
		if (school == 1.0) gain *= .94+.12*sin(31.0*u_spell.z+v_old.y);
		if (phase >= 3.0 && n.y > .48 && abs(delta.y) < .95*r)
		{
			vec2 local = delta.xz/r;
			if (school == 2.0) gain += ice(local,t,v_old.y);
			else if (school == 8.0 || school == 4.0 || school == 9.0)
			{
				float a = atan2(local.y,local.x+.00001) + t;
				float ring = length(local) - .78*(1.0-pow(1.0-t,5.0));
				gain += .42 * band(ring,.032) + .29 * band(ring+.085,.018)*smoothstep(-.4,.4,cos(a*12.0));
			}
		}
		gl_FragColor = vec4(tint*gain*power,0.0);
		return;
	}

	// Soft depth intersection for particles. Do not bend silhouettes in front of the spell.
	power *= smoothstep(-.04,.12,scene.z-z);
	if (power < .002) discard;
	if (layer >= 0.0)
	{
		float shape = school == 2.0 ? abs(p.x)+abs(p.y) : d*d;
		float spark = 1.0-smoothstep(.08,1.0,shape);
		gl_FragColor = vec4((tint+.48*spark)*power*spark,0.0);
		return;
	}

	bool charging = phase == 0.0;
	bool flight = phase == 2.0;
	float wave = charging ? .84-.68*t : flight ? .54 : .12+.83*(1.0-(1.0-t)*(1.0-t));
	float angle = atan2(p.y,p.x+.00001)+v_old.y;
	float contour = d;
	if (school == 1.0 || school == 10.0)
		contour += .03*sin(7.0*angle-t*8.0) + .015*sin(15.0*angle+9.0*t);
	if (school == 2.0 || school == 8.0)
		contour *= cos(mod(angle+.523599,1.047198)-.523599)/.9;
	float edge = band(contour-wave,.052);
	float frame = u_spell.z*19.0 + v_old.y;
	vec2 at = p / (charging ? .68-.35*t : flight ? .85 : .55+.38*t);
	if (school == 1.0)
	{
		at.x *= 1.1 + .26*at.y;
		at.x += .13*sin(6.0*at.y-u_spell.z*9.0+v_old.y);
		at.y = at.y*.74-.18;
	}
	float smoke = mix(wisps(at,floor(frame)),wisps(at,floor(frame)+1.0),fract(frame));
	float glow = smoke*.65 + edge*(flight ? .048 : .14);
	if (school == 1.0)
	{
		tint += vec3(.6,1.18,.25)*smoothstep(.26,.65,smoke);
		glow += .33*smoke + .1*edge*max(0.0,sin(5.0*angle+t*3.0));
	}
	if (school == 2.0 || school == 8.0) glow *= phase == 4.0 ? .43 : .86;
	if (school == 5.0 || school == 10.0)
		glow += .3*max(0.0,sin(angle*3.0+d*13.0-t*7.0))*(1.0-d)*d*3.0;
	if (school == 7.0 || school == 6.0)
		glow += .52*band(d-wave*.58,.039)*smoothstep(-.35,.2,sin(angle*3.0+t*9.0));
	if (school == 4.0 || school == 9.0)
		glow += .62*band(min(abs(p.x),abs(p.y)),.035)*(1.0-smoothstep(.0,.68,d));
	if (school == 8.0 || school == 3.0)
	{
		float a = atan2(p.y,p.x+.00001)+u_spell.z;
		glow += band(d-wave*.8,.026)*max(0.0,cos(a*6.0))*.44;
	}
	float bend = (band(d-wave,.115) + (smoke-.25)*.6*(1.0-d))*power*clearAim*u_spell.w;
	vec2 shift = vec2(p.x,-p.y)/max(d,.12) * (charging ? -1.0 : 1.0);
	vec2 tap = uv + shift * (3.4*bend) * u_pCam[4].zw;
	float opacity = min(.78,abs(bend));
	if (viewPos(tap,texture2DLod(s_pDepth,tap,0.0).x).z < z-.04) opacity = 0.0;
	vec3 refracted = texture2DLod(s_pColor,tap,0.0).xyz;
	float shade = school == 5.0 ? .4*power*smoke : 0.0;
	gl_FragColor = vec4(tint*glow*power + refracted*opacity,min(1.0,opacity+shade));
}
