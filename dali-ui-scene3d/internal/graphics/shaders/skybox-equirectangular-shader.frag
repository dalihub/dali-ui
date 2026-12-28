//@name skybox-equirectangular-shader.frag

//@version 100

precision highp float;

// Fragment shader for a skybox in equirectangular projection

UNIFORM sampler2D uSkyBoxEquirectangularTexture;

UNIFORM_BLOCK FragBlock
{
  UNIFORM lowp vec4   uColor;
  UNIFORM highp float uIntensity;
};

INPUT highp vec3 vTexCoord;

// Take the sample direction as interpolated from the cube's local position,
// and use this direction vector and the spherical to cartesian coordinate
// conversion to sample the equirectangular map as if it's a cube map.

const highp float M_1_PI  = 0.31830988618; // The reciprocal of pi in radians
const highp float M_1_2PI = 0.15915494309; // The reciprocal of 2*pi in radians

const highp vec2 inverseAtan = vec2(M_1_2PI, M_1_PI);

highp vec2 SampleEquirectangularMapAsCubeMap(highp vec3 v)
{
  highp vec2 uv = vec2(atan(v.z, v.x), asin(clamp(v.y, -1.0, 1.0)));
  uv *= inverseAtan;
  uv += 0.5;
  return uv;
}

void main()
{
  // Project the equirectangular map to a cube's faces
  highp vec2 uv = SampleEquirectangularMapAsCubeMap(normalize(vTexCoord));

  // Flip the texture UVs vertically
  highp vec2 uvFlipped = vec2(uv.x, 1.0 - uv.y);

  mediump vec4 texColor = TEXTURE(uSkyBoxEquirectangularTexture, uvFlipped);
  texColor.rgb *= uIntensity;
  gl_FragColor = texColor * uColor;
}
