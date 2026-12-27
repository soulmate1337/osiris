$input v_texcoord0, v_world, v_now, v_old

#include "post_common.sh"

// Clear ice: the world bent behind it, white veins inside, a sky and a sun on its faces.

SAMPLER2D(s_pDepth, 0);
SAMPLER2D(s_pColor, 1);
uniform vec4 u_spell[2]; // aim, time, refraction; direction to the sun
uniform vec4 u_pTone[3];

float hash(vec3 p)
{
	p = fract(p*.1031);
	p += dot(p,p.yzx+33.33);
	return fract((p.x+p.y)*p.z);
}

float noise(vec3 p)
{
	vec3 i = floor(p);
	vec3 f = fract(p);
	f = f*f*(3.0-2.0*f);
	return mix(
		mix(mix(hash(i),hash(i+vec3(1.0,0.0,0.0)),f.x),mix(hash(i+vec3(0.0,1.0,0.0)),hash(i+vec3(1.0,1.0,0.0)),f.x),f.y),
		mix(mix(hash(i+vec3(0.0,0.0,1.0)),hash(i+vec3(1.0,0.0,1.0)),f.x),mix(hash(i+vec3(0.0,1.0,1.0)),hash(i+vec3(1.0,1.0,1.0)),f.x),f.y),f.z);
}

void main()
{
	vec2 uv = gl_FragCoord.xy*u_pCam[4].zw;
	float z = v_old.x;
	vec3 n = normalize(cross(dFdy(v_world),dFdx(v_world)));
	float behind = viewPos(uv,texture2DLod(s_pDepth,uv,0.0).x).z;
	if (behind < z-.01) discard;

	float melted = v_now.y;
	float crumble = noise(v_world*9.0+v_now.x);
	if (melted > 0.0 && crumble < melted*1.05) discard;

	if (v_now.w < -.5)
	{
		// Dark rock out of the depth, lava in its cracks, glowing where it has just broken.
		vec3 at = vec3(v_texcoord0.x*1.1,v_texcoord0.y*v_old.z*3.2,v_now.x);
		float grain = noise(at*3.1);
		float seam = 1.0-smoothstep(.0,.043,abs(noise(at*1.25+11.0)-.5));
		vec3 o = normalize(worldPos(vec3(0.0,0.0,0.0))-v_world);
		if (dot(n,o) < 0.0) n = -n;
		float day = max(0.0,dot(n,u_spell[1].xyz));
		float low = 1.0-v_texcoord0.y;
		vec3 rock = vec3(.092,.066,.08)*(.41+1.15*grain)*(u_pTone[0].xyz*.7+u_pTone[2].xyz*day);
		rock += vec3(.58,.011,.033)*v_now.z*pow(1.0-clamp(dot(n,o),0.0,1.0),3.0);
		float hot = v_now.z*(seam*(.28+.58*low)+.24*low*low*low);
		hot *= .42+.9*grain;
		if (melted > 0.0) hot += .75*(1.0-smoothstep(0.0,.09,crumble-melted*1.05));
		rock += vec3(1.35,.008,.036)*hot + vec3(.3,.077,.064)*hot*hot;
		gl_FragColor = vec4(mix(texture2DLod(s_pColor,uv,0.0).xyz,rock,fogFactor(vec3(0.0,0.0,z))),1.0);
		return;
	}

	vec3 cam = worldPos(vec3(0.0,0.0,0.0));
	vec3 v = normalize(cam-v_world);
	if (dot(n,v) < 0.0) n = -n;
	// Not quite flat: ice melts and freezes again.
	vec3 q = v_world*(7.0/max(.25,v_old.z*.7+.3));
	vec3 bump = vec3(noise(q),noise(q+19.0),noise(q+47.0))-.5;
	n = normalize(n+.42*bump);
	float facing = max(0.0,dot(n,v));

	vec3 right = worldDir(vec3(1.0,0.0,0.0));
	vec3 up = worldDir(vec3(0.0,1.0,0.0));
	vec2 bend = vec2(dot(n,right),-dot(n,up))*(-.5*min(v_old.y*2.4,.5)/max(z,1.0))*vec2(u_pCam[0].x,u_pCam[0].y);
	vec2 tap = clamp(uv+bend,.001,.999);
	if (viewPos(tap,texture2DLod(s_pDepth,tap,0.0).x).z < z-.05) tap = uv;
	vec3 back = texture2DLod(s_pColor,tap,0.0).xyz;

	vec3 sky = u_pTone[0].xyz;
	vec3 sun = u_pTone[2].xyz;
	vec3 l = u_spell[1].xyz;
	// The thicker the ice in front of the world, the bluer.
	vec3 color = back*mix(vec3(.66,.86,.95),vec3(.27,.52,.68),facing);

	float cloud = noise(q*1.7+5.0)*.6+noise(q*4.1)*.4;
	float vein = 1.0-smoothstep(.0,.045,abs(noise(q*vec3(1.3,.8,1.3)+31.0)-.5));
	float foot = v_now.w == 1.0 ? 0.0 : 1.0-smoothstep(.0,.4,v_texcoord0.y);
	float milk = clamp(.1+.65*smoothstep(.42,.8,cloud)+.4*vein+.55*foot*(.5+cloud),0.0,.85);
	vec3 inside = vec3(.5,.71,.86)*sky*.72 + vec3(.95,.9,.8)*sun*(.25+.65*max(0.0,dot(n,l)));
	color = mix(color,inside,milk);

	// Edges catch the light.
	float k = abs(fract(v_texcoord0.x)-.5)*2.0;
	float soft = max(fwidth(v_texcoord0.x)*2.5,.05);
	float edge = smoothstep(1.0-soft-.05,1.0,k)*(1.0-smoothstep(.35,.9,fwidth(v_texcoord0.x)));
	color += vec3(.42,.52,.58)*edge*(.4+.6*sky.y);

	vec3 mirror = reflect(-v,n);
	float fresnel = .05+.95*pow(1.0-facing,4.5);
	vec3 heaven = mix(vec3(.2,.24,.24),vec3(.72,.86,1.0),smoothstep(-.25,.6,mirror.y))*sky;
	color = mix(color,heaven,min(.8,fresnel));
	float shine = max(0.0,dot(mirror,l));
	color += vec3(1.0,.95,.85)*(sun*3.2*pow(shine,70.0) + sun*.35*pow(shine,9.0));

	color += vec3(.1,.34,.52)*v_now.z*(.35+.65*cloud)*(1.0+1.5*step(melted*1.05,crumble)*(1.0-smoothstep(0.0,.12,crumble-melted*1.05))*step(.001,melted));
	// Keep the caster and targeting line readable through the near side of Icy Air.
	float alpha = 1.0;
	if (v_now.w == 2.0)
	{
		float side = abs(uv.x-.5)*u_pCam[4].x*u_pCam[4].w;
		float aperture = 1.0-smoothstep(.14,.46,side);
		float aim = 1.0-smoothstep(.05,.18,length((uv-u_spell[0].xy)*u_pCam[4].xy)*u_pCam[4].w);
		alpha -= .94*v_old.w*max(aperture,aim);
	}
	gl_FragColor = vec4(mix(texture2DLod(s_pColor,uv,0.0).xyz,color,fogFactor(vec3(0.0,0.0,z)))*alpha,alpha);
}
