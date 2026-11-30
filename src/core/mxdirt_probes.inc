/* fork: weather probe for the plan (steps 3, 4), read only: the 16 dwords from the game's deformation scale on
   (RA_GAME_DEFORMATION_RVA), logged as "weather_raw" at track load and whenever one changes (checked once a second). */
static void ra_weather_watch(void){
 static uint32_t last[16];static uint64_t gen,tick;const uint64_t now=GetTickCount64();
 if(!ra_log||!ra_image||(gen==ra_generation&&now-tick<1000))return;
 const int first=gen!=ra_generation;gen=ra_generation;tick=now;uint32_t raw[16];
 if(!ra_read(NULL,(uint64_t)(uintptr_t)ra_image+RA_GAME_DEFORMATION_RVA,raw,sizeof(raw))||(!first&&!memcmp(raw,last,sizeof(raw))))return;
 memcpy(last,raw,sizeof(raw));float fv[16];memcpy(fv,raw,sizeof(fv));
 fprintf(ra_log,"{\"kind\":\"weather_raw\",\"from\":\"0x%x\",\"first\":%d,\"int\":[",RA_GAME_DEFORMATION_RVA,first);
 for(int k=0;k<16;k++)fprintf(ra_log,"%s%d",k?",":"",(int)raw[k]);fprintf(ra_log,"],\"float\":[");
 for(int k=0;k<16;k++)fprintf(ra_log,"%s%.5g",k?",":"",(double)fv[k]);fprintf(ra_log,"]}\n");fflush(ra_log);
}
