//@name npatch-visual-shader.vert

//@version 100

precision highp float;

INPUT highp vec2 aPosition;
OUTPUT highp vec2 vTexCoord;
OUTPUT highp vec2 vMaskTexCoord;

UNIFORM_BLOCK VertBlock
{
  UNIFORM highp mat4 uMvpMatrix;
  UNIFORM highp vec3 uSize;
  UNIFORM highp float viewEffectiveScale;
  UNIFORM highp vec2 uNinePatchFactorsX[FACTOR_SIZE_X];
  UNIFORM highp vec2 uNinePatchFactorsY[FACTOR_SIZE_Y];
  UNIFORM lowp  float visualTransformUseEffectiveScale;
};

UNIFORM_BLOCK VisualVertBlock
{
  //Visual size and offset
  UNIFORM highp vec2 offset;
  UNIFORM highp vec2 size;
  UNIFORM highp vec2 extraSize;
  UNIFORM mediump vec4 offsetSizeMode;
  UNIFORM mediump vec2 origin;
  UNIFORM mediump vec2 pivot;
};

void main()
{
  highp vec2 fixedFactor = vec2(uNinePatchFactorsX[int((aPosition.x + 1.0) * 0.5)].x, uNinePatchFactorsY[int((aPosition.y + 1.0) * 0.5)].x);
  highp vec2 stretch= vec2(uNinePatchFactorsX[int((aPosition.x) * 0.5)].y, uNinePatchFactorsY[int((aPosition.y) * 0.5)].y );

  highp vec2 fixedTotal = vec2(uNinePatchFactorsX[FACTOR_SIZE_X - 1].x, uNinePatchFactorsY[FACTOR_SIZE_Y - 1].x);
  highp vec2 stretchTotal = vec2(uNinePatchFactorsX[FACTOR_SIZE_X - 1].y, uNinePatchFactorsY[FACTOR_SIZE_Y - 1].y);

  highp float effectiveScale = mix(1.0, viewEffectiveScale, visualTransformUseEffectiveScale);
  highp vec2 visualSize = mix(size * uSize.xy, size * effectiveScale, offsetSizeMode.zw) + extraSize * viewEffectiveScale;
  highp vec2 visualOffset = mix(offset * uSize.xy, offset * effectiveScale, offsetSizeMode.xy);

  // The fixed frame is in source pixels, which are natural units like the natural size, so it is drawn
  // at the view's effective scale; scale it down further if it is bigger than visualSize.
  highp float fixedScale = min(viewEffectiveScale, min(visualSize.x / fixedTotal.x, visualSize.y / fixedTotal.y));

  highp vec4 gridPosition = vec4(fixedFactor * fixedScale + (visualSize.xy - fixedTotal * fixedScale) * stretch / stretchTotal, 0.0, 1.0);
  highp vec4 vertexPosition = gridPosition;
  vertexPosition.xy -= visualSize.xy * vec2(0.5, 0.5);
  vertexPosition.xy += pivot*visualSize + visualOffset + origin * uSize.xy;
  vertexPosition = uMvpMatrix * vertexPosition;

  vTexCoord = (fixedFactor + stretch) / (fixedTotal + stretchTotal);
  vMaskTexCoord = gridPosition.xy / visualSize;

  gl_Position = vertexPosition;
}
