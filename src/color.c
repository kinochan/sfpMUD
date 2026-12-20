#include "conf.h"
#include "string.h"

#define CNUL ""

/* Plain Colors */
#define CNRM "\x1B[0;0m"
#define CRED "\x1B[31m"
#define CGRN "\x1B[32m"
#define CYEL "\x1B[33m"
#define CBLU "\x1B[34m"
#define CMAG "\x1B[35m"
#define CCYN "\x1B[36m"
#define CWHT "\x1B[37m"
#define CBLK "\x1B[30m"

/* Bold Colors */
#define BRED "\x1B[1;31m"
#define BGRN "\x1B[1;32m"
#define BYEL "\x1B[1;33m"
#define BBLU "\x1B[1;34m"
#define BMAG "\x1B[1;35m"
#define BCYN "\x1B[1;36m"
#define BWHT "\x1B[1;37m"
#define BBLK "\x1B[1;30m"

/* Backgrounds */
#define BKRED "\x1B[41m"
#define BKGRN "\x1B[42m"
#define BKYEL "\x1B[43m"
#define BKBLU "\x1B[44m"
#define BKMAG "\x1B[45m"
#define BKCYN "\x1B[46m"
#define BKWHT "\x1B[47m"
#define BKBLK "\x1B[40m"

/* Underline, Flashing */
#define UNDER "\x1B[4m"
#define FLASH "\x1B[5m"

/* Gray colors */
#define CSIL "\x1B[38m"
#define BSIL "\x1B[1;38m"

const char *COLOR_LIST[] = {
    CNRM, CRED, CGRN, CYEL, CBLU, CMAG, CCYN, CWHT, CBLK,
    BRED, BGRN, BYEL, BBLU, BMAG, BCYN, BWHT, BBLK,
    BKRED, BKGRN, BKYEL, BKBLU, BKMAG, BKCYN, BKWHT, BKBLK,
    UNDER, FLASH, CSIL, BSIL
};
const int MAX_COLORS = sizeof(COLOR_LIST) / sizeof(COLOR_LIST[0]);

int isnum(char i)
{
  return( (i >= '0') && (i <= '9') );
}
void proc_color(char *inbuf, size_t size, int color)
{
register int j=0,p=0;
int c,k,max;
char out_buf[32768];
size_t out_size = size < sizeof(out_buf) ? size : sizeof(out_buf);
if(inbuf[0] == '\0') return;
while(inbuf[j]!='\0')
{
if(  (inbuf[j]=='&') &&
isnum(inbuf[j+1]) && isnum(inbuf[j+2]) )
{
c=(inbuf[j+1]-'0')*10 + inbuf[j+2]-'0';
if(c>MAX_COLORS) c = 0;
max=strlen(COLOR_LIST[c]);
j+=3;
if(color)
  for(k=0;k<max && (size_t)p < out_size - 1;k++)
      { out_buf[p] = COLOR_LIST[c][k]; p++; }
 }
else if ((size_t)p < out_size - 1) {out_buf[p] = inbuf[j]; j++;p++;}
 else { j++; }
}
out_buf[p] = '\0';
memcpy(inbuf, out_buf, (size_t)p + 1);
}
