/* fork, plan step 3: sun exposure and sun / shade drying on a small grid.
   Build: zig cc -std=c11 -O1 -UNDEBUG -I src/core -I src/shared tests/test_sun.c -o build/test_sun.exe */
#include <assert.h>
#include <stdio.h>
#include "mxb_soil_weather.h"
int main(void){
    const int S=128;MxbSoilSim *s=mxb_soil_sim_create(S,64.f,64.f,.001f,0.f,1.f);assert(s); /* .5 m cells */
    s->base=calloc((size_t)S*S,sizeof(float));s->sun=calloc((size_t)S*S,1);assert(s->base&&s->sun);
    /* a 2 m wall at columns 70..72; a ramp rising toward -x (faces +x) at columns 20..30 */
    for(int r=0;r<S;r++){for(int c=70;c<=72;c++)s->base[(size_t)r*S+c]=2.f;for(int c=20;c<=30;c++)s->base[(size_t)r*S+c]=(float)(30-c)*.25f;}
    /* sun low in the +x direction (elevation ~27 deg) */
    const float n=sqrtf(1.f+.25f);s->sun_dir[0]=1.f/n;s->sun_dir[1]=.5f/n;s->sun_dir[2]=0.f;s->sun_gain=1.f;
    const float shade=mxb_wx_exposure(s,66,64),open=mxb_wx_exposure(s,90,64),face=mxb_wx_exposure(s,25,64),behind=mxb_wx_exposure(s,40,64);
    printf("shade %.2f open %.2f face %.2f open_far %.2f\n",shade,open,face,behind);
    assert(shade==0.f);assert(fabsf(open-1.f)<1e-4f);assert(face>1.2f);assert(fabsf(behind-1.f)<1e-4f);
    /* a sun from -z is a shade on the +row side of a wall running along x (row +1 = world -z) */
    for(int c=0;c<S;c++)s->base[(size_t)90*S+c]=2.f;
    s->sun_dir[0]=0.f;s->sun_dir[1]=.5f/n;s->sun_dir[2]=-1.f/n;
    assert(mxb_wx_exposure(s,100,88)==0.f&&mxb_wx_exposure(s,100,92)==1.f);
    s->sun_dir[0]=1.f/n;s->sun_dir[2]=0.f;for(int c=0;c<S;c++)s->base[(size_t)90*S+c]=0.f;
    /* drying: worked cells in shade get wetter than the track, sunny faces drier, open ground stays */
    const size_t ks=(size_t)64*S+66,ko=(size_t)64*S+90,kf=(size_t)64*S+25;s->mat[ks]=s->mat[ko]=s->mat[kf]=1;
    s->p.moisture=.35f;s->p.drying=1.f;MxbWeatherStats st;memset(&st,0,sizeof(st));
    for(int i=0;i<200000;i++)mxb_soil_weather_step(s,.02f,0.f,8000u,&st);
    printf("moist_off shade %d open %d face %d (sun %llu shade %llu)\n",s->moist_off[ks],s->moist_off[ko],s->moist_off[kf],(unsigned long long)st.sun_cells,(unsigned long long)st.shade_cells);
    assert(s->moist_off[ks]>5&&s->moist_off[ko]==0&&s->moist_off[kf]<-3);assert(st.shade_cells==1&&st.sun_cells==2);
    /* rain or gain 0: no sun term */
    s->sun_gain=0.f;const int8_t was=s->moist_off[ks];for(int i=0;i<20000;i++)mxb_soil_weather_step(s,.02f,0.f,8000u,&st);assert(s->moist_off[ks]==was);
    mxb_soil_sim_destroy(s);puts("test_sun ok");return 0;
}
