#include <time.h>

bool getNtpTime(struct tm& timeInfo);

char dateTime[25];

int freeMemory()
{
 return ESP.getFreeHeap();
}


void GetFreeMemory()
{
 log("Free memory: %d", (int)(freeMemory()));
}

char* getDateTime()
{
   struct tm timeInfo;
   if (!getNtpTime(timeInfo))
   {
       strcpy(dateTime, "Sem hora NTP");
       return dateTime;
   }

   if (strftime(dateTime, sizeof(dateTime), "%Y-%m-%d %H:%M:%S", &timeInfo) == 0)
       strcpy(dateTime, "Erro ao formatar hora");

   return dateTime;
}


void Fcopy(char* buf, int n, const __FlashStringHelper *ifsh)
{
  const char PROGMEM *p = (const char PROGMEM *)ifsh;
  int i = 0;
  uint8_t c  = 0;
  do
  {
    c = pgm_read_byte(p++);
    buf[i++] = c;
  } while ( c != 0 && i < n);
}

