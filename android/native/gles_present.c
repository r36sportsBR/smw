/* Android reference presenter; no software presentation fallback. */
#include <SDL.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "util.h"
#include "config.h"

static SDL_Window *win;
static SDL_GLContext ctx;
static GLuint program, tex, vbo;
static GLint pos, uv, sampler;
static int width, height, tw, th, backend=2;
static uint8 *pixels;
static size_t capacity;
static FILE *csv;
static uint64 logic_ticks, logic_count, frame, begin, last_present;
static uint64 freq;
static double ms(uint64 t) { return 1000.0 * (double)t / freq; }
void AndroidBenchLogic(uint64 ticks) { logic_ticks += ticks; ++logic_count; }

static GLuint shader(GLenum kind, const char *source) {
  GLuint s=glCreateShader(kind); GLint ok=0; glShaderSource(s,1,&source,0);
  glCompileShader(s); glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
  if(!ok){char log[512]; glGetShaderInfoLog(s,sizeof(log),0,log); SDL_LogError(SDL_LOG_CATEGORY_RENDER,"shader: %s",log); glDeleteShader(s); return 0;}
  return s;
}
static void destroy(void) {
  if(csv){fclose(csv);csv=NULL;}
  if(ctx){glDeleteTextures(1,&tex);glDeleteBuffers(1,&vbo);glDeleteProgram(program);SDL_GL_DeleteContext(ctx);ctx=NULL;}
  free(pixels);pixels=NULL;capacity=0;
}
static bool init(SDL_Window *window) {
  win=window; ctx=SDL_GL_CreateContext(win);
  if(!ctx){SDL_LogError(SDL_LOG_CATEGORY_RENDER,"EGL context: %s",SDL_GetError());return false;}
  const char *renderer=(const char*)glGetString(GL_RENDERER);
  const char *vendor=(const char*)glGetString(GL_VENDOR);
  const char *version=(const char*)glGetString(GL_VERSION);
  SDL_Log("SMW_GL backend=GLES%d vendor=%s renderer=%s version=%s",backend,vendor?vendor:"?",renderer?renderer:"?",version?version:"?");
  if(!renderer || !strstr(renderer,"Mali") || strstr(renderer,"ANGLE") || strstr(renderer,"SwiftShader") || strstr(renderer,"llvmpipe")) {
    SDL_LogError(SDL_LOG_CATEGORY_RENDER,"Expected native Mali hardware; refusing fallback");destroy();return false;
  }
  if(SDL_GL_SetSwapInterval(1)<0) SDL_Log("SMW swap interval unavailable: %s",SDL_GetError());
  const char *vs="attribute vec2 aPos; attribute vec2 aUV; varying vec2 vUV; void main(){vUV=aUV;gl_Position=vec4(aPos,0.,1.);}";
  const char *fs="precision mediump float; varying vec2 vUV; uniform sampler2D uTex; void main(){gl_FragColor=vec4(texture2D(uTex,vUV).bgr,1.);}";
  GLuint v=shader(GL_VERTEX_SHADER,vs), f=shader(GL_FRAGMENT_SHADER,fs);
  if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);destroy();return false;}
  program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glLinkProgram(program);glDeleteShader(v);glDeleteShader(f);
  GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok){destroy();return false;}
  pos=glGetAttribLocation(program,"aPos");uv=glGetAttribLocation(program,"aUV");sampler=glGetUniformLocation(program,"uTex");
  if(pos<0||uv<0||sampler<0){destroy();return false;}
  const GLfloat verts[]={-1,-1,0,1, 1,-1,1,1, -1,1,0,0, 1,1,1,0};
  glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STATIC_DRAW);
  glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glClearColor(0,0,0,1);
  freq=SDL_GetPerformanceFrequency();
  csv=fopen("benchmark.csv","w");if(csv){setvbuf(csv,NULL,_IOFBF,65536);fprintf(csv,"frame,backend,ppu_width,ppu_height,drawable_width,drawable_height,logic_count,logic_cpu_ms,ppu_copy_cpu_ms,submit_cpu_ms,swap_wall_ms,interval_ms,draw_calls,vertices,upload_bytes\n");}
  SDL_DisplayMode dm; if(SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(win),&dm)==0)SDL_Log("SMW_DISPLAY %dx%d refresh_integer=%d",dm.w,dm.h,dm.refresh_rate);
  return glGetError()==GL_NO_ERROR;
}
static void start(int w,int h,uint8 **out,int *pitch){
  if(w<=0||h<=0||w>512||h>240){SDL_LogError(SDL_LOG_CATEGORY_RENDER,"Invalid PPU dimensions");abort();}
  size_t need=(size_t)w*h*4;
  if(need>capacity){void *p=realloc(pixels,need);if(!p)abort();pixels=p;capacity=need;}
  width=w;height=h;*out=pixels;*pitch=w*4;begin=SDL_GetPerformanceCounter();
}
static void end(void){
  uint64 ppu_done=SDL_GetPerformanceCounter();
  int dw,dh;SDL_GL_GetDrawableSize(win,&dw,&dh);
  if(dw<=0||dh<=0)return;
  int vw=dw,vh=dh;
  if((int64_t)dw*height>(int64_t)dh*width)vw=(int)((int64_t)dh*width/height);
  else vh=(int)((int64_t)dw*height/width);
  glViewport(0,0,dw,dh);glClear(GL_COLOR_BUFFER_BIT);
  glViewport((dw-vw)/2,(dh-vh)/2,vw,vh);
  glUseProgram(program);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);
  glPixelStorei(GL_UNPACK_ALIGNMENT,4);
  if(tw!=width||th!=height){glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);tw=width;th=height;}
  glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  glUniform1i(sampler,0);glBindBuffer(GL_ARRAY_BUFFER,vbo);
  glEnableVertexAttribArray(pos);glEnableVertexAttribArray(uv);
  glVertexAttribPointer(pos,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(void*)0);
  glVertexAttribPointer(uv,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(void*)(2*sizeof(GLfloat)));
  glDrawArrays(GL_TRIANGLE_STRIP,0,4);
  uint64 submitted=SDL_GetPerformanceCounter();
  SDL_GL_SwapWindow(win);
  uint64 done=SDL_GetPerformanceCounter();++frame;
  if(csv){fprintf(csv,"%llu,%d,%d,%d,%d,%d,%llu,%.4f,%.4f,%.4f,%.4f,%.4f,1,4,%zu\n",(unsigned long long)frame,backend,width,height,dw,dh,(unsigned long long)logic_count,ms(logic_ticks),ms(ppu_done-begin),ms(submitted-ppu_done),ms(done-submitted),last_present?ms(done-last_present):0.0,(size_t)width*height*4);if(frame%120==0)fflush(csv);}
  last_present=done;logic_ticks=logic_count=0;
}
void OpenGLRenderer_Create(struct RendererFuncs *f) {
  FILE *b=fopen("backend.txt","r");if(b){if(fgetc(b)=='3')backend=3;fclose(b);}
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,backend);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,0);SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,0);
  *f=(struct RendererFuncs){init,destroy,start,end};
}
