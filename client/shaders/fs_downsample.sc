$input v_texcoord0

/*
 * Copyright 2018 Eric Arnebäck. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include <bgfx_shader.sh>

SAMPLER2D(s_gBufferAlbedo, 0);
// ВАЖНО
// Сэмплер переиспользован. Мне просто лень создать ещё сотни лишних сэмплиров

// pixel size of the target texture.
uniform vec4 u_pixelSize;

void main()
{
    //gl_FragColor = texture2D(s_tex, v_texcoord0);
    //return;

    // Почему-то здесь экран двоится

	vec2 halfpixel = 0.5 * vec2(u_pixelSize.x, u_pixelSize.y);
	vec2 oneepixel = 1.0 * vec2(u_pixelSize.x, u_pixelSize.y);

	vec2 uv = v_texcoord0.xy;

	vec4 sum = vec4(0.0, 0.0, 0.0, 0.0);

	sum += (4.0/32.0) * texture2D(s_gBufferAlbedo, uv).rgba;

	sum += (4.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(-halfpixel.x, -halfpixel.y) );
	sum += (4.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(+halfpixel.x, +halfpixel.y) );
	sum += (4.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(+halfpixel.x, -halfpixel.y) );
	sum += (4.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(-halfpixel.x, +halfpixel.y) );

	sum += (2.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(+oneepixel.x, 0.0) );
	sum += (2.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(-oneepixel.x, 0.0) );
	sum += (2.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(0.0, +oneepixel.y) );
	sum += (2.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(0.0, -oneepixel.y) );

	sum += (1.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(+oneepixel.x, +oneepixel.y) );
	sum += (1.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(-oneepixel.x, +oneepixel.y) );
	sum += (1.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(+oneepixel.x, -oneepixel.y) );
	sum += (1.0/32.0) * texture2D(s_gBufferAlbedo, uv + vec2(-oneepixel.x, -oneepixel.y) );

	gl_FragColor.xyzw = sum;
}