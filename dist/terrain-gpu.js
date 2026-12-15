/* Experimental terrain backend. Original art, camera and gameplay remain authoritative. */
const SporeTerrainGPU = (() => {
  const vertex = `#version 300 es
  void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
  }`;
  const fragment = `#version 300 es
  precision highp float;
  uniform sampler2D uRoad;
  uniform vec2 uSize;
  uniform vec4 uCamera; // horizon, focal length, lane width, lateral offset
  uniform vec2 uMotion; // distance, bend
  uniform vec3 uShoulder;
  out vec4 pixel;
  void main() {
    float y = uSize.y - gl_FragCoord.y;
    float begin = uCamera.x + uCamera.y * 11.0 / 91.0;
    if (y < begin) { pixel = vec4(0.0); return; }
    float scale = (y - uCamera.x) / uCamera.y;
    float z = 11.0 / scale - 11.0;
    float bend = uMotion.y * z * z / (z + 34.0) * 0.061;
    float span = 6.0 * scale * uCamera.z;
    float center = uSize.x * 0.5 + (bend - uCamera.w) * scale * uCamera.z;
    float x = (gl_FragCoord.x - center) / span + 0.5;
    float v = 1.0 - mod((uMotion.x + z + 30.0) * 256.0, 1024.0) / 1024.0;
    // Derivatives from the continuous road coordinate avoid a texture seam.
    float continuousV = -(uMotion.x + z + 30.0) * 0.25;
    vec2 dx = vec2(dFdx(x), dFdx(continuousV));
    vec2 dy = vec2(dFdy(x), dFdy(continuousV));
    vec3 roadColor = textureGrad(uRoad, vec2(clamp(x,0.0,1.0),v),dx,dy).rgb;
    float inside = smoothstep(0.0, 1.0 / max(span, 1.0), min(x, 1.0-x));
    pixel = vec4(mix(uShoulder, roadColor, inside), 1.0);
  }`;
  function make() {
    const canvas = document.createElement('canvas');
    const gl = canvas.getContext('webgl2', {
      alpha:true, antialias:false, depth:false, stencil:false,
      premultipliedAlpha:false, preserveDrawingBuffer:false
    });
    if (!gl) return null;
    let failed = false;
    canvas.addEventListener('webglcontextlost', e => { e.preventDefault(); failed = true; });
    function shader(type, source) {
      const s = gl.createShader(type);
      gl.shaderSource(s,source); gl.compileShader(s);
      if (!gl.getShaderParameter(s,gl.COMPILE_STATUS)) {
        const log=gl.getShaderInfoLog(s); gl.deleteShader(s); throw Error(log || 'Shader compilation failed');
      }
      return s;
    }
    const program=gl.createProgram();
    const vs=shader(gl.VERTEX_SHADER,vertex),fs=shader(gl.FRAGMENT_SHADER,fragment);
    gl.attachShader(program,vs);gl.attachShader(program,fs);gl.linkProgram(program);
    gl.deleteShader(vs);gl.deleteShader(fs);
    if(!gl.getProgramParameter(program,gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(program) || 'Shader link failed');
    const u = Object.fromEntries(['uRoad','uSize','uCamera','uMotion','uShoulder'].map(n=>[n,gl.getUniformLocation(program,n)]));
    const vao=gl.createVertexArray(), textures=new Map();
    gl.useProgram(program);gl.bindVertexArray(vao);gl.uniform1i(u.uRoad,0);
    function textureFor(source) {
      if(textures.has(source)) return textures.get(source);
      const tex=gl.createTexture();
      gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,tex);
      gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL,false);
      gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,source);
      gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);
      gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.REPEAT);
      gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);
      gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);
      gl.generateMipmap(gl.TEXTURE_2D);
      if(gl.getError()!==gl.NO_ERROR) { gl.deleteTexture(tex);throw Error('Terrain texture upload failed'); }
      textures.set(source,tex);
      return tex;
    }
    return {
      draw(source,{width,height,horizon,focal,lane,offset,distance,wind,night}) {
        if(failed||gl.isContextLost()||!width||!height) return null;
        try {
          if(canvas.width!==width)canvas.width=width;
          if(canvas.height!==height)canvas.height=height;
          gl.viewport(0,0,width,height);
          gl.useProgram(program);gl.bindVertexArray(vao);
          gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,textureFor(source));
          gl.uniform2f(u.uSize,width,height);
          gl.uniform4f(u.uCamera,horizon,focal,lane,offset);
          gl.uniform2f(u.uMotion,distance,wind);
          gl.uniform3f(u.uShoulder,...(night?[73/255,33/255,69/255]:[134/255,72/255,40/255]));
          gl.drawArrays(gl.TRIANGLES,0,3);
          return canvas;
        } catch(e) { failed=true;return null; }
      }
    };
  }
  return { create(){try{return make()}catch(e){return null}} };
})();
