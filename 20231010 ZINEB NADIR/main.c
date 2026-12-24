/* NEREID - Futuristic Underwater World
   ZINEB NADIR | 20231010 | Computer Graphics
   C99 / Win32 / OpenGL 1.1 and GLU. All textures are procedural. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
static HWND wnd;
static HDC dc;
static HGLRC rc;
static GLuint fontBase;
#define PI 3.14159265358979323846
#define TAU (2*PI)
#define MAX(a,b) ((a)>(b)?(a):(b))
static int W=1280,H=820,light=1,textures=1,glass=1,life=1,bubbles=1,rays=1,deep=0,paused=0,orbit=0,labels=1;
static float yaw=13,pitch=19,dist=35,t=0,speed=1;
static GLUquadric *q;
static GLuint tx[4];
static unsigned seed=20231010;
static float rnd(void){seed=1664525U*seed+1013904223U;return (seed>>8)/16777216.f;}
static float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
static float rad(float a){return a*PI/180;}
static void view(int v){orbit=0;if(v==0){yaw=13;pitch=19;dist=35;}if(v==1){yaw=-27;pitch=9;dist=31;}if(v==2){yaw=4;pitch=62;dist=44;}}
static void reset(void){light=textures=glass=life=bubbles=rays=labels=1;deep=paused=orbit=0;t=0;speed=1;view(0);}
static void tick(float dt){if(!paused){t=fmodf(t+dt*speed,3600);if(orbit)yaw=fmodf(yaw+dt*6,360);}}
static void key(int k){switch(k){
 case '1':view(0);break;case '2':view(1);break;case '3':view(2);break;
 case 'D':deep=!deep;break;case 'L':light=!light;break;
 case 'T':textures=!textures;break;case 'G':glass=!glass;break;
 case 'F':life=!life;break;case 'B':bubbles=!bubbles;break;
 case 'V':rays=!rays;break;case 'N':labels=!labels;break;
 case 'C':orbit=!orbit;break;case ' ':paused=!paused;break;case 'R':reset();break;
 case 'Z':dist=clampf(dist-2,14,65);break;case 'X':dist=clampf(dist+2,14,65);break;
 case '+':speed=clampf(speed*1.25f,.25f,4);break;case '-':speed=clampf(speed/1.25f,.25f,4);break;
}}
static void col(float r,float g,float b){glColor3f(r,g,b);}
static void lit(void){if(light)glEnable(GL_LIGHTING);else glDisable(GL_LIGHTING);}
static void unlit(void){glDisable(GL_LIGHTING);}
static void tex(int i){if(textures&&i>=0){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,tx[i]);}else glDisable(GL_TEXTURE_2D);}
static void blend(int on){if(on){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);}else{glDepthMask(GL_TRUE);glDisable(GL_BLEND);}}
static void makeTextures(void){
 unsigned char p[128*128*3];int x,y,k,i;glGenTextures(4,tx);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
 for(i=0;i<4;i++){
  for(y=0;y<128;y++)for(x=0;x<128;x++){
   float n=rnd(),u=x*TAU/128,v=y*TAU/128,a=sinf(u*3+v*2+sinf(v*3)),b=sinf(v*4-u*2),r,g,bl;
   if(i==0){float ca=powf(fabsf(a*b),9);r=65+28*n+28*ca;g=115+22*n+50*ca;bl=120+25*n+45*ca;}
   else if(i==1){float seam=(x%32<2||y%32<2)?-.22:0;float z=.40+.10*n+seam;r=255*z;g=255*(z+.12);bl=255*(z+.18);}
   else if(i==2){float sc=.85+.12*sinf(u*8+sinf(v*5))*.7f+.08*n;r=255*sc;g=255*sc;bl=255*sc;}
   else{float stone=.56f+.11f*a+.09f*b+.13f*n;float vein=powf(fabsf(sinf(u*2+v*3+1.4f*a)),14);r=225*stone+19*vein;g=243*stone+18*vein;bl=251*stone+17*vein;}
   k=(y*128+x)*3;p[k]=(unsigned char)r;p[k+1]=(unsigned char)g;p[k+2]=(unsigned char)bl;
  }
  glBindTexture(GL_TEXTURE_2D,tx[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,128,128,0,GL_RGB,GL_UNSIGNED_BYTE,p);
 }
}
static void ball(float x,float y,float z,float a,float b,float c,float r,float g,float bl,int texture){
 tex(texture);col(r,g,bl);glPushMatrix();glTranslatef(x,y,z);glScalef(a,b,c);
 gluQuadricTexture(q,texture>=0&&textures?GL_TRUE:GL_FALSE);gluSphere(q,1,28,16);glPopMatrix();tex(-1);
}
static void tube(float x,float y,float z,float a,float b,float h,float r,float g,float bl,int texture){
 tex(texture);col(r,g,bl);glPushMatrix();glTranslatef(x,y,z);glRotatef(-90,1,0,0);gluQuadricTexture(q,texture>=0&&textures?GL_TRUE:GL_FALSE);
 gluCylinder(q,a,b,h,36,4);gluDisk(q,0,a,36,1);glTranslatef(0,0,h);gluDisk(q,0,b,36,1);glPopMatrix();tex(-1);
}
static void beam(float x,float y,float z,float X,float Y,float Z,float a,float r,float g,float b){
 float dx=X-x,dy=Y-y,dz=Z-z,len=sqrtf(dx*dx+dy*dy+dz*dz);if(len<.0001)return;
 tex(-1);col(r,g,b);glPushMatrix();glTranslatef(x,y,z);
 if(fabsf(dz/len)>.9999){if(dz<0)glRotatef(180,1,0,0);}else glRotatef(acosf(dz/len)*180/PI,-dy,dx,0);
 gluQuadricTexture(q,GL_FALSE);gluCylinder(q,a,a,len,12,1);glPopMatrix();
}
static void box(float x,float y,float z,float a,float b,float c,float r,float g,float bl){
 float l=-a/2,R=a/2,d=-b/2,U=b/2,n=-c/2,F=c/2;
 tex(-1);col(r,g,bl);glPushMatrix();glTranslatef(x,y,z);glBegin(GL_QUADS);
 glNormal3f(0,0,1);glVertex3f(l,d,F);glVertex3f(R,d,F);glVertex3f(R,U,F);glVertex3f(l,U,F);
 glNormal3f(0,0,-1);glVertex3f(R,d,n);glVertex3f(l,d,n);glVertex3f(l,U,n);glVertex3f(R,U,n);
 glNormal3f(1,0,0);glVertex3f(R,d,F);glVertex3f(R,d,n);glVertex3f(R,U,n);glVertex3f(R,U,F);
 glNormal3f(-1,0,0);glVertex3f(l,d,n);glVertex3f(l,d,F);glVertex3f(l,U,F);glVertex3f(l,U,n);
 glNormal3f(0,1,0);glVertex3f(l,U,F);glVertex3f(R,U,F);glVertex3f(R,U,n);glVertex3f(l,U,n);
 glNormal3f(0,-1,0);glVertex3f(l,d,n);glVertex3f(R,d,n);glVertex3f(R,d,F);glVertex3f(l,d,F);
 glEnd();glPopMatrix();
}
static void hoop(float R,float y,float thick,float r,float g,float b){
 int i,j;tex(-1);col(r,g,b);
 for(i=0;i<80;i++){float a=i*TAU/80,aa=(i+1)*TAU/80;glBegin(GL_QUAD_STRIP);
  for(j=0;j<=10;j++){float v=j*TAU/10,c=cosf(v),s=sinf(v);glNormal3f(c*cosf(a),s,c*sinf(a));glVertex3f((R+thick*c)*cosf(a),y+thick*s,(R+thick*c)*sinf(a));glNormal3f(c*cosf(aa),s,c*sinf(aa));glVertex3f((R+thick*c)*cosf(aa),y+thick*s,(R+thick*c)*sinf(aa));}glEnd();
 }
}
static float floorY(float x,float z){return -.75f+.19f*sinf(x*.47f+z*.27f)+.11f*cosf(x*.8f-z*.52f);}
static void seabed(void){
 int i,j;lit();tex(0);col(.60,.83,.78);
 for(i=-28;i<28;i++){glBegin(GL_QUAD_STRIP);for(j=-28;j<=28;j++){float x=i*1.45f,z=j*1.45f;glNormal3f(0,1,0);glTexCoord2f(x*.19f+t*.009f,z*.19f);glVertex3f(x,floorY(x,z),z);glTexCoord2f((x+1.45f)*.19f+t*.009f,z*.19f);glVertex3f(x+1.45f,floorY(x+1.45f,z),z);}glEnd();}
 tex(-1);
}
/* Rock and coral silhouettes. */
static void rock(float x,float z,float s,int variant){
 float y=floorY(x,z);glPushMatrix();glTranslatef(x,y,z);glRotatef(variant*67,0,1,0);
 ball(0,s*.22,0,s,s*.72,s*.66,.25,.38,.42,3);
 ball(s*.7,s*.12,-s*.15,s*.65,s*.44,s*.52,.29,.42,.44,3);glPopMatrix();
}
static void coralBranch(float x,float y,float z,float h,float tilt,float angle,int depth,float r,float g,float b){
 float X=x+h*sinf(tilt)*cosf(angle),Y=y+h*cosf(tilt),Z=z+h*sinf(tilt)*sinf(angle);
 beam(x,y,z,X,Y,Z,.045f+h*.065f,r,g,b);
 if(depth>0){coralBranch(X,Y,Z,h*.63f,tilt+.55f,angle+.9f,depth-1,r,g,b);coralBranch(X,Y,Z,h*.74f,tilt-.33f,angle-1.2f,depth-1,r*.92f,g,b);}
 else ball(X,Y,Z,.095,.11,.095,r,g,b,-1);
}
static void coral(float x,float z,float s,int type){
 float r=type==0?.98:type==1?.72:.96,g=type==0?.32:type==1?.30:.63,b=type==0?.40:type==1?.89:.31,y=floorY(x,z);
 tube(x,y,z,.15f*s,.20f*s,.16f*s,.24,.40,.43,-1);
 for(int j=0;j<5;j++)coralBranch(x,y+.1,z,s*(.65+.08*j),.20+.18*(j%3),j*TAU/5,2,r,g,b);
}
static void kelp(float x,float z,float h){
 float y=floorY(x,z);unlit();tex(-1);
 for(int j=0;j<4;j++){float ph=j*1.7f,t0=t*.8f+x*.4f;glBegin(GL_QUAD_STRIP);
  for(int k=0;k<=22;k++){float a=k/22.f,c=sinf(a*5+t0+ph)*a*.48f;float wx=(.12f+.12f*sinf(a*PI))*(1-a);col(.055f+.12f*a,.39f+.30f*a,.25f+.28f*a);glVertex3f(x+j*.17f+c-wx,y+a*h,z+j*.1f);glVertex3f(x+j*.17f+c+wx,y+a*h,z+j*.1f);}glEnd();
 }lit();
}
static void reef(void){
 static const float rp[][3]={{-16,7,2.4},{-14,10,1.55},{-12,12,1.2},{-17,-4,1.8},{-15,-10,2.7},{13,9,1.8},{16,5,2.5},{17,-7,2.4},{10,13,1.1},{-6,12,.8},{6,-12,1.5},{-6,-13,1.9},{21,-9,3.8},{-22,-11,4.0},{20,-18,4.5},{-17,-19,3.4}};
 for(int i=0;i<16;i++)rock(rp[i][0],rp[i][1],rp[i][2],i);
 for(int i=0;i<18;i++){float a=i*TAU/18,x=14.5f*cosf(a),z=10.8f*sinf(a);if(z>4||fabsf(x)>12)coral(x,z,.60f+.24f*(i%4),i%3);}
 for(int i=0;i<10;i++){float x=-17+i*.63f;kelp(x,-5-(i%3)*1.5f,2.5f+.6f*(i%4));}
 for(int i=0;i<9;i++)kelp(15+(i%3)*.8f,-8+i*.8f,2.6f+.4f*(i%4));
 /* Smaller reef clusters break up open sand without hiding the station. */
 for(int i=0;i<26;i++){
  float a=i*2.39996f,rr=10.2f+(i%5)*.83f,x=rr*cosf(a),z=rr*sinf(a);
  if(fabsf(x)>12.45f||z>6||z<-7.5f){
   coral(x,z,.35f+.13f*(i%5),i%3);
   if(i%2==0)rock(x+.7f,z+.3f,.33f+.13f*(i%4),i+21);
  }
 }
 for(int i=0;i<8;i++){kelp(-13.4f+i*.59f,8.4f+(i%3)*.7f,1.25f+.23f*(i%4));kelp(11.6f+i*.55f,9.05f+(i%3)*.5f,1.1f+.27f*(i%4));}
 for(int i=0;i<13;i++)rock(-24+i*4.0f,-21-(i%3)*2.2f,3.0f+(i%4)*.43f,i+50);
 /* Instrument towers have rotating beacons and cyan navigation lights. */
 for(int side=-1;side<=1;side+=2){
  float x=side*11.8f,z=1.6f,y=floorY(x,z);
  lit();tube(x,y,z,.53,.40,.20,.42,.60,.64,1);
  tube(x,y+.20,z,.14,.10,2.8,.44,.65,.71,1);
  ball(x,y+3.08,z,.28,.16,.28,.52,.73,.78,-1);
  unlit();ball(x,y+3.20,z,.13,.13,.13,.13,.8f+.2f*sinf(t*3+side),1,-1);lit();
  glPushMatrix();glTranslatef(x,y+2.92,z);glRotatef(t*28*side,0,1,0);
  box(0,0,0,.89,.085,.16,.52,.73,.78);
  for(int j=-1;j<=1;j+=2){unlit();ball(j*.46,0,0,.07,.07,.07,.30,.96,1,-1);lit();}glPopMatrix();
 }
 /* Tiny bioluminescent polyps around larger coral clusters. */
 unlit();for(int i=0;i<68;i++){
  float a=i*2.39996f,rr=9.4f+(i%7)*1.0f,x=rr*cosf(a),z=rr*sinf(a);
  if(z>6||fabsf(x)>12.5f||z<-7.5f)ball(x,floorY(x,z)+.09f,z,.07f,.09f,.07f,.18f,.76f+.16f*sinf(t*2+i),.91f,-1);
 }lit();
}
/* Habitat bases and internal research structures. */
static void platform(float x,float z,float R){
 lit();tube(x,-.5,z,R*.98,R*.91,.42,.27,.48,.57,1);tube(x,-.08,z,R*.91,R*.96,.30,.60,.78,.81,1);
 glPushMatrix();glTranslatef(x,0,z);unlit();hoop(R*.94,.23,.065,.18,.93,1);hoop(R*.81,.27,.03,.16,.52,.67);lit();
 for(int i=0;i<12;i++){float a=i*TAU/12;float X=R*.99*cosf(a),Z=R*.99*sinf(a);box(X,.03,Z,.27,.34,.27,.40,.66,.70);unlit();ball(X,.25,Z,.10,.07,.10,.31,.95,1,-1);lit();}glPopMatrix();
}
static void habitat(float x,float z,float R,int type){
 platform(x,z,R);glPushMatrix();glTranslatef(x,.23,z);lit();
 if(type==0){
  tube(0,0,0,1.45,1.25,.45,.54,.78,.79,1);
  tube(0,.45,0,.9,.66,R*.64,.38,.66,.76,1);
  for(int j=0;j<3;j++){float y=.75f+j*.84f;unlit();hoop(1.04,y,.065,.30,.98,1);lit();tube(0,y,0,1.09,1.05,.10,.69,.83,.87,1);}
  ball(0,R*.70,0,.83,.38,.83,.72,.94,.96,-1);
  for(int j=0;j<6;j++){float a=j*TAU/6,xx=R*.60*cosf(a),zz=R*.60*sinf(a);
   tube(xx,0,zz,.53,.50,.15,.49,.73,.76,1);
   ball(xx,.55,zz,.36,.56,.36,.27,.78,.54,-1);
   ball(xx+.2,.40,zz-.1,.22,.27,.25,.48,.83,.54,-1);
  }
 }else if(type==1){
  for(int j=0;j<3;j++){float xx=-1.05+j*1.04;tube(xx,0,0,.47,.44,1.38,.48,.73,.83,1);
   unlit();ball(xx,1.46,0,.42,.19,.42,.44,.92,1,-1);lit();
   glPushMatrix();glTranslatef(xx,0,0);unlit();hoop(.46,.47,.04,.32,.92,.97);hoop(.45,1.17,.04,.32,.92,.97);lit();glPopMatrix();}
  box(0,.36,1.02,2.65,.55,.48,.44,.61,.69);
  unlit();box(0,.62,1.28,2.42,.06,.015,.24,.96,.92);lit();
 }else{
  tube(0,0,0,1.33,1.27,.28,.64,.81,.86,1);
  tube(0,.28,0,.57,.51,1.54,.42,.67,.76,1);
  ball(0,1.97,0,.95,.36,.95,.68,.91,.94,-1);
  glPushMatrix();glTranslatef(0,1.05,0);unlit();hoop(.82,.1,.06,.41,.94,1);lit();glPopMatrix();
  for(int j=0;j<5;j++){float a=j*TAU/5;ball(1.85*cosf(a),.48,1.85*sinf(a),.38,.48,.38,.57,.40,.80,-1);}
 }
 glPopMatrix();
}
/* Transparent hemispheres with meridian and latitude ribs. */
static void dome(float x,float z,float R){
 int i,j;tex(-1);glPushMatrix();glTranslatef(x,.25,z);
 if(glass){
  unlit();blend(1);
  for(i=0;i<16;i++){float a=i*PI/32,b=(i+1)*PI/32;glBegin(GL_QUAD_STRIP);
   for(j=0;j<=72;j++){float v=j*TAU/72;float glint=.015f+.19f*powf(MAX(0,cosf(v+.85f)),12);glColor4f(.22,.85,.99,.075f+glint);glVertex3f(R*cosf(a)*cosf(v),R*sinf(a),R*cosf(a)*sinf(v));glVertex3f(R*cosf(b)*cosf(v),R*sinf(b),R*cosf(b)*sinf(v));}glEnd();}
  blend(0);
 }
 unlit();
 for(i=0;i<10;i++){float a=i*TAU/10;glColor3f(.45,.86,.93);glLineWidth(1.4);glBegin(GL_LINE_STRIP);for(j=0;j<=36;j++){float p=j*PI/72;glVertex3f(R*cosf(p)*cosf(a),R*sinf(p),R*cosf(p)*sinf(a));}glEnd();}
 for(i=1;i<=3;i++){float a=i*PI/8;hoop(R*cosf(a),R*sinf(a),.023,.40,.78,.88);}
 hoop(R,.015,.095,.23,.94,1);ball(0,R+.03,0,.11,.11,.11,.58,1,1,-1);glLineWidth(1);lit();glPopMatrix();
}
static void connector(float x1,float z1,float x2,float z2){
 float dx=x2-x1,dz=z2-z1,len=sqrtf(dx*dx+dz*dz);
 glPushMatrix();glTranslatef(x1,.66,z1);glRotatef(atan2f(dx,dz)*180/PI,0,1,0);
 lit();box(0,-.37,len/2,1.67,.28,len,.42,.65,.74);
 for(int i=0;i<=8;i++){
  float z=len*i/8;glPushMatrix();glTranslatef(0,0,z);glRotatef(90,1,0,0);unlit();hoop(.84,0,.055,.37,.89,.99);lit();glPopMatrix();
 }
 unlit();blend(1);glColor4f(.21,.76,.95,.13);
 for(int j=0;j<24;j++){float a=j*PI/24,b=(j+1)*PI/24;glBegin(GL_QUADS);glVertex3f(.84*cosf(a),.84*sinf(a),0);glVertex3f(.84*cosf(b),.84*sinf(b),0);glVertex3f(.84*cosf(b),.84*sinf(b),len);glVertex3f(.84*cosf(a),.84*sinf(a),len);glEnd();}blend(0);
 lit();glPopMatrix();
}
/* Animated fish with articulated tail and fins. */
static void fish(float x,float y,float z,float s,float angle,int type,float phase){
 float r=type==0?1:type==1?.23:.86,g=type==0?.64:type==1?.84:.34,b=type==0?.18:type==1?1:.65;
 glPushMatrix();glTranslatef(x,y,z);glRotatef(angle,0,1,0);glScalef(s,s,s);lit();
 ball(0,0,0,.65,.25,.18,r,g,b,2);
 ball(.45,.02,.13,.065,.065,.05,.025,.065,.09,-1);ball(.45,.02,-.13,.065,.065,.05,.025,.065,.09,-1);
 glPushMatrix();glTranslatef(-.5,0,0);glRotatef(sinf(t*8+phase)*26,0,1,0);col(r*.75,g*.83,b);
 glBegin(GL_TRIANGLES);glNormal3f(0,0,1);glVertex3f(0,0,0);glVertex3f(-.46,.31,0);glVertex3f(-.33,0,0);glVertex3f(0,0,0);glVertex3f(-.33,0,0);glVertex3f(-.46,-.31,0);glEnd();glPopMatrix();
 col(r,g,b);glBegin(GL_TRIANGLES);glVertex3f(-.25,.16,0);glVertex3f(.04,.45,0);glVertex3f(.32,.16,0);glVertex3f(.2,-.05,.14);glVertex3f(-.12,-.31,.38);glVertex3f(-.31,-.07,.13);glEnd();
 glPopMatrix();
}
static void school(void){
 if(!life)return;
 for(int i=0;i<26;i++){float a=t*.15f+i*.095f;float x=10.5f*cosf(a)-2.8f+(i%3)*.40f,z=-3.0f+7.2f*sinf(a)+(i%4)*.33f,y=6.0f+.40f*sinf(a*2+i*.7f)+(i%3)*.29f;float angle=atan2f(-7.2f*cosf(a),-10.5f*sinf(a))*180/PI;fish(x,y,z,.55f+(i%5)*.065f,angle,i%3,i);}
 for(int i=0;i<9;i++){float a=t*.23f+i*.24f;fish(-11+3.3f*cosf(a),2.1f+.22f*(i%4),8+2.2f*sinf(a),.55f,atan2f(-2.2f*cosf(a),-3.3f*sinf(a))*180/PI,0,i);}
}
static void jelly(float x,float z,float y,float s,float ph){
 if(!life)return;
 glPushMatrix();glTranslatef(x,y+.5f*sinf(t*.7f+ph),z);glScalef(s,s,s);unlit();blend(1);
 col(.65,.42,.94);
 for(int i=0;i<12;i++){float a=i*PI/24,b=(i+1)*PI/24;glBegin(GL_QUAD_STRIP);
  for(int j=0;j<=36;j++){float v=j*TAU/36;glColor4f(.58,.48,.97,.23f+.13f*sinf(v)*sinf(v));glVertex3f(.9*cosf(a)*cosf(v),.72*sinf(a),.9*cosf(a)*sinf(v));glVertex3f(.9*cosf(b)*cosf(v),.72*sinf(b),.9*cosf(b)*sinf(v));}glEnd();}
 glLineWidth(1.4);
 for(int j=0;j<11;j++){float a=j*TAU/11;glBegin(GL_LINE_STRIP);for(int k=0;k<25;k++){float v=k/24.f,r=.65f+.16f*sinf(v*7+t*1.7f+j);glColor4f(.76,.58,1,.7f*(1-v)+.1f);glVertex3f(r*cosf(a)+.12f*sinf(v*8+t+j),-v*2.2f,r*sinf(a));}glEnd();}
 glLineWidth(1);blend(0);lit();glPopMatrix();
}
/* A distant manta ray glides above the research station. */
static void manta(void){
 if(!life)return;
 float a=t*.115f+.9f,x=13*cosf(a),z=-11+4*sinf(a),y=9.5f+.45f*sinf(a*2);
 glPushMatrix();glTranslatef(x,y,z);glRotatef(atan2f(-4*cosf(a),-13*sinf(a))*180/PI,0,1,0);lit();
 ball(0,0,0,1.18,.22,.56,.16,.36,.43,-1);ball(.83,-.04,0,.38,.14,.46,.19,.43,.48,-1);
 for(int side=-1;side<=1;side+=2){
  glBegin(GL_QUAD_STRIP);for(int i=0;i<=16;i++){
   float u=i/16.f,Z=side*u*2.7f,Y=sinf(t*1.5f+u*2)*u*.60f,lead=.94f-.72f*u-.38f*u*u,trail=-1.04f+.38f*u+.46f*u*u;
   glNormal3f(0,1,0);col(.11+.12f*u,.32+.10f*u,.41+.12f*u);glVertex3f(lead,Y,Z);col(.12,.28,.36);glVertex3f(trail,Y-.08f,Z);
  }glEnd();
 }
 beam(-.94,0,0,-2.7,-.08,.15f*sinf(t),.045,.15,.34,.40);
 glPopMatrix();
}
/* Research submarine, animated propeller and search beam. */
static void submarine(void){
 float a=t*.14f,x=9.8f*cosf(a),z=7.7f+2.8f*sinf(a),y=2.9f+.35f*sinf(a*2),heading=atan2f(-2.8f*cosf(a),-9.8f*sinf(a))*180/PI;
 glPushMatrix();glTranslatef(x,y,z);glRotatef(heading,0,1,0);lit();
 ball(0,0,0,1.9,.69,.72,.87,.72,.28,-1);
 ball(.85,.10,0,.94,.60,.63,.39,.80,.89,-1);
 ball(1.10,.12,.36,.62,.50,.025,.13,.45,.59,-1);
 ball(1.10,.12,-.36,.62,.50,.025,.13,.45,.59,-1);
 ball(-.30,.66,0,.40,.26,.33,.78,.84,.80,-1);
 box(-.4,.89,0,.075,.47,.075,.56,.76,.80);
 for(int j=0;j<2;j++){float zz=j?-.81:.81;ball(-.76,-.14,zz,.64,.23,.24,.71,.80,.79,-1);unlit();ball(-1.23,-.14,zz,.13,.16,.17,.23,.93,1,-1);lit();}
 for(int j=0;j<3;j++)ball(-.76+j*.40,.06,.69,.12,.12,.045,.31,.62,.73,-1);
 glPushMatrix();glTranslatef(-1.89,0,0);glRotatef(t*190,1,0,0);
 for(int j=0;j<3;j++){glPushMatrix();glRotatef(j*120,1,0,0);box(0,.32,0,.13,.55,.12,.62,.78,.82);glPopMatrix();}glPopMatrix();
 unlit();ball(1.72,-.20,0,.17,.18,.23,.90,.99,1,-1);
 if(rays){blend(1);glBegin(GL_TRIANGLE_FAN);glColor4f(.51,.91,1,.20);glVertex3f(1.7,-.20,0);glColor4f(.51,.91,1,0);for(int j=0;j<=30;j++){float p=j*TAU/30;glVertex3f(6.7,-.20+1.1*cosf(p),1.1*sinf(p));}glEnd();blend(0);}
 lit();glPopMatrix();
}
/* Rising bubble particles and underwater dust. */
static void particles(void){
 if(!bubbles)return;
 unlit();blend(1);glPointSize(2);
 glBegin(GL_POINTS);for(int i=0;i<180;i++){float x=(i*137%370)/10.f-18.5f,z=(i*97%270)/10.f-13.5f,y=fmodf(i*.79f+t*(.22f+.06f*(i%4)),13)-.3f;glColor4f(.53,.89,1,.18f+.28f*(i%3)/3);glVertex3f(x+.3f*sinf(t+i),y,z);}glEnd();
 for(int i=0;i<26;i++){float y=fmodf(i*.46f+t*.55f,10.f),x=-9.5f+.38f*sinf(i+t*.6f),z=1.2f+.23f*cosf(i+t*.5f);float R=.065f+.028f*(i%4);
  glColor4f(.57,.91,1,.52);glBegin(GL_LINE_LOOP);for(int k=0;k<14;k++){float a=k*TAU/14;glVertex3f(x+R*cosf(a),y+R*sinf(a),z);}glEnd();}
 glPointSize(1);blend(0);lit();
}
static void printText(const char *s){
 glPushAttrib(GL_LIST_BIT);glListBase(fontBase-32);glCallLists((GLsizei)strlen(s),GL_UNSIGNED_BYTE,s);glPopAttrib();
}
static void text(float x,float y,const char*s,float r,float g,float b){col(r,g,b);glRasterPos2f(x,y);printText(s);}
static void rect(float x,float y,float w,float h,float r,float g,float b,float a){glColor4f(r,g,b,a);glBegin(GL_QUADS);glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();}
static void begin2d(void){unlit();tex(-1);glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,W,0,H,-1,1);glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();}
static void end2d(void){glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glEnable(GL_DEPTH_TEST);}
static void background(void){begin2d();glBegin(GL_QUADS);col(.013,.065,.115);glVertex2f(0,0);glVertex2f(W,0);col(deep?.018:.09,deep?.12:.42,deep?.23:.53);glVertex2f(W,H);glVertex2f(0,H);glEnd();end2d();}
static void landmark(const char*s,float x,float y,float z){unlit();glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);col(.025,.10,.16);glRasterPos3f(x,y,z);glBitmap(0,0,0,0,1,-1,NULL);printText(s);col(.66,.97,1);glRasterPos3f(x,y,z);printText(s);glEnable(GL_DEPTH_TEST);}
static void hud(void){
 char s[200];begin2d();
 if(rays){blend(1);for(int j=0;j<6;j++){float x=W*(.035f+j*.15f)+W*.022f*sinf(j*2.8f)+18*sinf(t*.18f+j);glBegin(GL_QUADS);glColor4f(.34,.90,1,deep?.018:.052);glVertex2f(x,H);glVertex2f(x+W*.035f,H);glColor4f(.32,.84,.99,0);glVertex2f(x+W*.24f,H*.21f);glVertex2f(x+W*.14f,H*.21f);glEnd();}blend(0);}
 blend(1);rect(0,H-81,W,81,.012,.047,.081,.96);rect(0,0,W,94,.012,.047,.081,.97);rect(0,H-82,W,1,.24,.82,.88,1);rect(0,94,W,1,.24,.82,.88,1);
 rect(21,H-38,6,20,.29,.96,.85,1);
 text(38,H-33,"NEREID  /  FUTURISTIC UNDERWATER WORLD",.75,.99,.98);
 text(38,H-59,"ZINEB NADIR   -   20231010   |   COMPUTER GRAPHICS",.52,.78,.85);
 if(W>1050){text(W-220,H-33,deep?"ABYSS MODE":"REEF MODE",.42,.97,.85);text(W-220,H-59,paused?"SIMULATION PAUSED":"SIMULATION ACTIVE",.69,.85,.92);}
 snprintf(s,sizeof s,"LIGHT %s   TEXTURES %s   GLASS %s   MARINE LIFE %s   SPEED %.2fx (+/-)",light?"ON":"OFF",textures?"ON":"OFF",glass?"ON":"OFF",life?"ON":"OFF",speed);
 text(22,69,s,.39,.91,.90);
 text(22,45,"DRAG / ARROWS: CAMERA    1 2 3: VIEWS    C: ORBIT    Z X / WHEEL: ZOOM    SPACE: PAUSE",.82,.91,.94);
 text(22,21,"D: DEPTH  L: LIGHT  T: TEXTURES  G: GLASS  F: FISH  B: BUBBLES  V: RAYS  N: LABELS  R: RESET",.58,.77,.85);
 blend(0);end2d();
}
static void resize(int w,int h){W=MAX(w,1);H=MAX(h,1);glViewport(0,0,W,H);glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(47,(double)W/H,.25,130);glMatrixMode(GL_MODELVIEW);}
static int setup(void){
 glClearColor(.015,.09,.14,1);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glEnable(GL_NORMALIZE);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);glShadeModel(GL_SMOOTH);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
 q=gluNewQuadric();if(!q)return 0;gluQuadricNormals(q,GLU_SMOOTH);makeTextures();resize(W,H);
 HFONT font=CreateFontA(-17,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,FIXED_PITCH,"Consolas");HGDIOBJ old;
 fontBase=glGenLists(96);if(!font||!fontBase){if(font)DeleteObject(font);return 0;}old=SelectObject(dc,font);
 int ok=wglUseFontBitmapsA(dc,32,96,fontBase);SelectObject(dc,old);DeleteObject(font);if(!ok)return 0;
 return 1;
}
static void render(void){
 float p=rad(pitch),a=rad(yaw),hd=dist*cosf(p);
 GLfloat sun[]={-9,22,7,0},fill[]={4,6,7,1};
 GLfloat amb[]={deep?.19:.30,deep?.29:.44,deep?.42:.54,1};
 GLfloat diffuse[]={deep?.24:.62,deep?.51:.83,deep?.83:1,1},blue[]={.12,.58,.85,1},fog[]={deep?.012:.035,deep?.065:.20,deep?.14:.29,1};
 glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glLoadIdentity();background();
 gluLookAt(hd*sinf(a),dist*sinf(p)+3.4f,hd*cosf(a),0,3,0,0,1,0);
 glLightModelfv(GL_LIGHT_MODEL_AMBIENT,amb);glLightfv(GL_LIGHT0,GL_POSITION,sun);glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);glEnable(GL_LIGHT0);
 glLightfv(GL_LIGHT1,GL_POSITION,fill);glLightfv(GL_LIGHT1,GL_DIFFUSE,blue);glLightf(GL_LIGHT1,GL_LINEAR_ATTENUATION,.043f);glEnable(GL_LIGHT1);
 glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogfv(GL_FOG_COLOR,fog);glFogf(GL_FOG_START,deep?16:28);glFogf(GL_FOG_END,deep?58:76);
 seabed();reef();
 habitat(0,0,5.1,0);habitat(-9,-2.8,3.35,1);habitat(9,-2.8,3.35,2);
 connector(-6.5,-2.1,-4.25,-.7);connector(4.25,-.7,6.5,-2.1);
 /* A landing and navigation path illuminated along the seabed. */
 for(int i=0;i<10;i++){
  float z=5.2f+i*.47f;
  lit();box(0,floorY(0,z)+.08f,z,1.65,.12,.40,.35,.54,.62);
  unlit();box(-.79,floorY(-.79,z)+.18f,z,.09,.06,.31,.19,.85,1);
  box(.79,floorY(.79,z)+.18f,z,.09,.06,.31,.19,.85,1);
 }lit();
 school();manta();submarine();
 dome(0,0,5.1);dome(-9,-2.8,3.35);dome(9,-2.8,3.35);
 jelly(-13,3,6.8,1.0,1);jelly(13,0,6.3,.84,3);jelly(-6,-9,8.3,.65,4);
 particles();
 if(labels){landmark("CENTRAL BIODOME",-3.1,5.7,0);landmark("RESEARCH LAB",-11.4,4.15,-2.8);landmark("OBSERVATORY",7.5,4.15,-2.8);}
 hud();
}
static void cleanup(void){if(q)gluDeleteQuadric(q);glDeleteTextures(4,tx);
 if(fontBase)glDeleteLists(fontBase,96);
}
static int running=1,ready=0,drag=0,lastx,lasty,active=1;
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_CLOSE:running=0;return 0;
 case WM_DESTROY:running=0;PostQuitMessage(0);return 0;
 case WM_ERASEBKGND:return 1;
 case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize.x=1080;((MINMAXINFO*)l)->ptMinTrackSize.y=620;return 0;
 case WM_SIZE:active=w!=SIZE_MINIMIZED;if(ready)resize(LOWORD(l),HIWORD(l));else{W=MAX(1,LOWORD(l));H=MAX(1,HIWORD(l));}return 0;
 case WM_LBUTTONDOWN:drag=1;lastx=(short)LOWORD(l);lasty=(short)HIWORD(l);SetCapture(h);return 0;
 case WM_LBUTTONUP:drag=0;ReleaseCapture();return 0;
 case WM_CAPTURECHANGED:drag=0;return 0;
 case WM_MOUSEMOVE:if(drag){int x=(short)LOWORD(l),y=(short)HIWORD(l);yaw+=(x-lastx)*.3f;pitch=clampf(pitch+(y-lasty)*.25f,4,85);lastx=x;lasty=y;}return 0;
 case WM_MOUSEWHEEL:dist=clampf(dist-((short)HIWORD(w)/120.f)*2,14,65);return 0;
 case WM_KEYDOWN:
 if(w==VK_ESCAPE){running=0;return 0;}
 if(w==VK_LEFT)yaw-=5;else if(w==VK_RIGHT)yaw+=5;else if(w==VK_UP)pitch=clampf(pitch+4,4,85);else if(w==VK_DOWN)pitch=clampf(pitch-4,4,85);else if(w==VK_ADD||w==VK_OEM_PLUS)key('+');else if(w==VK_SUBTRACT||w==VK_OEM_MINUS)key('-');else if(!(l&(1L<<30)))key((int)w);return 0;
 }return DefWindowProcA(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE prev,LPSTR cmd,int show){
 WNDCLASSA wc;PIXELFORMATDESCRIPTOR pfd;RECT r={0,0,1280,820};MSG msg;DWORD last,now;int fmt,result=1;
 (void)prev;(void)cmd;memset(&wc,0,sizeof wc);wc.style=CS_OWNDC;wc.lpfnWndProc=proc;wc.hInstance=instance;wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.lpszClassName="NereidZineb";
 if(!RegisterClassA(&wc))goto fail;AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 wnd=CreateWindowA(wc.lpszClassName,"NEREID - ZINEB NADIR 20231010",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,instance,NULL);if(!wnd)goto fail;dc=GetDC(wnd);if(!dc)goto fail;
 memset(&pfd,0,sizeof pfd);pfd.nSize=sizeof pfd;pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=24;pfd.iLayerType=PFD_MAIN_PLANE;
 fmt=ChoosePixelFormat(dc,&pfd);if(!fmt||!SetPixelFormat(dc,fmt,&pfd))goto fail;rc=wglCreateContext(dc);if(!rc||!wglMakeCurrent(dc,rc))goto fail;if(!setup())goto fail;
 ready=1;ShowWindow(wnd,show);UpdateWindow(wnd);last=GetTickCount();
 while(running){while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){running=0;break;}TranslateMessage(&msg);DispatchMessageA(&msg);}if(!running)break;now=GetTickCount();if(active){tick(clampf((now-last)*.001f,0,.1f));render();SwapBuffers(dc);}last=now;Sleep(active?15:70);}
 result=0;goto done;
fail:MessageBoxA(wnd,"Could not initialize Windows OpenGL. Check linker options and graphics driver.","NEREID",MB_OK|MB_ICONERROR);
done:ready=0;if(rc){if(wglGetCurrentContext()==rc){cleanup();wglMakeCurrent(NULL,NULL);}wglDeleteContext(rc);}if(dc&&wnd)ReleaseDC(wnd,dc);if(wnd)DestroyWindow(wnd);UnregisterClassA(wc.lpszClassName,instance);return result;
}
