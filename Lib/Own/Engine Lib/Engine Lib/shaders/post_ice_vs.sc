$input a_position, i_data0, i_data1, i_data2
$output v_texcoord0, v_world, v_now, v_old

#include "post_common.sh"

// A crystal of ice (SpellDraw.h): a_position is side 0-6, height 0-1, radius.
// i_data0: foot, length. i_data1: direction, radius. i_data2: seed, melt, glow, type.
// Type 1 is a falling icicle, 2 Icy Air, -1 rock.

float dice(float a, float b) { return fract(sin(a*12.9898 + b*78.233)*43758.5453); }

void main()
{
	vec3 axis = i_data1.xyz;
	vec3 side = normalize(cross(axis,abs(axis.y) > .9 ? vec3(1.0,0.0,0.0) : vec3(0.0,1.0,0.0)));
	vec3 other = cross(axis,side);
	float seed = i_data2.x;
	float k = mod(a_position.x,6.0);
	float height = a_position.y;

	// Every side has its own width and shoulder. Icicles are long cones instead.
	float wide = a_position.z * (.72+.56*dice(seed,k));
	float rise = height;
	if (height > .5 && height < .9) rise += .3*(dice(seed,k+7.0)-.5);
	if (i_data2.w == 1.0)
	{
		if (height > .5 && height < .9) wide *= .62;
		wide *= .9+.2*sin(rise*23.0+seed);
	}
	float angle = (k + .5*(dice(seed,k+13.0)-.5))*1.047198 + seed;
	vec2 lean = (vec2(dice(seed,3.0),dice(seed,5.0))-.5)*.9*rise*rise;
	vec2 o = vec2(cos(angle),sin(angle))*wide + (i_data2.w == 1.0 ? vec2(0.0,0.0) : lean);
	vec3 p = i_data0.xyz + axis*(rise*i_data0.w) + (side*o.x + other*o.y)*i_data1.w;

	vec3 cam = worldPos(vec3(0.0,0.0,0.0));
	v_texcoord0 = vec2(a_position.x,height);
	v_world = p;
	v_now = i_data2;
	v_old = vec4(dot(p-cam,worldDir(vec3(0.0,0.0,1.0))),i_data1.w,i_data0.w,0.0);
	if (i_data2.w == 2.0)
	{
		// Icy Air blades lean radially outwards. Only fade the ones facing the camera.
		vec2 toEye = cam.xz-i_data0.xz;
		float facing = dot(toEye,normalize(axis.xz))/max(.01,length(toEye));
		v_old.w = smoothstep(.08,.76,facing);
	}
	gl_Position = mul(u_viewProj,vec4(p,1.0));
}
