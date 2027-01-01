// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

attribute vec2 a_position;
attribute vec2 a_texcoord;
attribute vec4 a_color;
attribute vec4 a_effect;

uniform mat4 u_mvp;

varying vec2 v_texcoord;
varying vec4 v_color;
varying vec4 v_effect;

void main()
{
  v_texcoord = a_texcoord;
  v_color = a_color;
  v_effect = a_effect;
  gl_Position = u_mvp * vec4(a_position, 0.0, 1.0);
}

/* EOF */
