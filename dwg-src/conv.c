/* Atelier 2D -> DWG (R2000) using the LibreDWG dwg_add_* API.
   Input /in.txt, one primitive per line (y already up, angles in degrees):
     L layer x1 y1 x2 y2
     C layer cx cy r
     A layer cx cy r start end
     P layer closed n x1 y1 ... xn yn
     T layer x y height rotation center text...
   Layers: contour detail cote axe. Output /out.dwg. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif
#include "dwg.h"
#include "dwg_api.h"

static const char *LN[4]={"contour","detail","cote","axe"};
static const int LC[4]={7,5,30,1};

EMSCRIPTEN_KEEPALIVE int atelier_dwg(const char *in, const char *out){
  FILE *f=fopen(in,"rb"); if(!f) return -1;
  Dwg_Data *dwg=dwg_new_Document(R_2000,0,0);
  if(!dwg){fclose(f);return -2;}
  Dwg_Object *ms=dwg_model_space_object(dwg);
  Dwg_Object_BLOCK_HEADER *hdr=ms->tio.object->tio.BLOCK_HEADER;
  BITCODE_H lay[4];
  for(int i=0;i<4;i++){
    Dwg_Object_LAYER *l=dwg_add_LAYER(dwg,LN[i]);
    l->color.index=LC[i];
    int er=0;Dwg_Object *o=dwg_obj_generic_to_object(l,&er);
    lay[i]=dwg_add_handleref(dwg,5,o->handle.value,NULL);
  }
  static char line[65536]; int n=0;
  while(fgets(line,sizeof line,f)){
    char t=line[0]; char ln[32]; int off=0; int li=0;
    if(sscanf(line+1," %31s%n",ln,&off)!=1) continue;
    for(int i=0;i<4;i++) if(!strcmp(ln,LN[i])) li=i;
    char *p=line+1+off; Dwg_Object_Entity *com=NULL;
    if(t=='L'){dwg_point_3d a={0},b={0};if(sscanf(p,"%lf %lf %lf %lf",&a.x,&a.y,&b.x,&b.y)!=4)continue;
      Dwg_Entity_LINE *e=dwg_add_LINE(hdr,&a,&b);if(e)com=e->parent;}
    else if(t=='C'){dwg_point_3d c={0};double r;if(sscanf(p,"%lf %lf %lf",&c.x,&c.y,&r)!=3)continue;
      Dwg_Entity_CIRCLE *e=dwg_add_CIRCLE(hdr,&c,r);if(e)com=e->parent;}
    else if(t=='A'){dwg_point_3d c={0};double r,s,en;if(sscanf(p,"%lf %lf %lf %lf %lf",&c.x,&c.y,&r,&s,&en)!=5)continue;
      Dwg_Entity_ARC *e=dwg_add_ARC(hdr,&c,r,s*M_PI/180,en*M_PI/180);if(e)com=e->parent;}
    else if(t=='P'){int cl,k,used;if(sscanf(p,"%d %d%n",&cl,&k,&used)!=2||k<2||k>100000)continue;p+=used;
      dwg_point_2d *pts=calloc(k,sizeof *pts);int ok=1;
      for(int i=0;i<k;i++){if(sscanf(p,"%lf %lf%n",&pts[i].x,&pts[i].y,&used)!=2){ok=0;break;}p+=used;}
      if(ok){Dwg_Entity_LWPOLYLINE *e=dwg_add_LWPOLYLINE(hdr,k,pts);if(e){if(cl)e->flag|=512;com=e->parent;}}
      free(pts);}
    else if(t=='T'){dwg_point_3d a={0};double h,rot;int ctr,used;
      if(sscanf(p,"%lf %lf %lf %lf %d %n",&a.x,&a.y,&h,&rot,&ctr,&used)<5)continue;
      char *txt=p+used;size_t L=strlen(txt);while(L&&(txt[L-1]=='\n'||txt[L-1]=='\r'))txt[--L]=0;if(!L)continue;
      Dwg_Entity_TEXT *e=dwg_add_TEXT(hdr,txt,&a,h);
      if(e){e->rotation=rot*M_PI/180;if(ctr){e->horiz_alignment=1;e->alignment_pt.x=a.x;e->alignment_pt.y=a.y;}com=e->parent;}}
    if(com){com->layer=lay[li];n++;}
  }
  fclose(f);
  remove(out);
  int err=dwg_write_file(out,dwg);
  dwg_free(dwg);
  return err>=DWG_ERR_CRITICAL?err:0;
}
#ifndef __EMSCRIPTEN__
int main(int c,char**v){int r=atelier_dwg(v[1],v[2]);printf("ret %d\n",r);return r;}
#endif
