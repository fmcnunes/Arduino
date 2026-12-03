#ifndef ARDPRINTF
#define ARDPRINTF
#define ARDBUFFER 300 //Buffer for storing intermediate strings. Performance may vary depending on size.
#include <stdarg.h>
#include <Arduino.h> //To allow function to run from any file in a project


#define FLASHLOGBUFFER 300

static bool mqttlog(const char* format, va_list args) {
  const size_t messageBufferSize = 192;
  char message[messageBufferSize];
  const int prefixLength = snprintf(
    message,
    sizeof(message),
    "%s\t",
    getDateTime()
  );

  if (prefixLength < 0 ||
      static_cast<size_t>(prefixLength) >= sizeof(message))
    return false;

  const size_t remainingSize = sizeof(message) - prefixLength;
  const int formattedLength = vsnprintf(
    message + prefixLength,
    remainingSize,
    format,
    args
  );

  if (formattedLength < 0 ||
      static_cast<size_t>(formattedLength) >= remainingSize)
    return false;

  return logMQTT(message);
}

bool mqttlog(const __FlashStringHelper* flashFormat, ...) {
  char format[FLASHLOGBUFFER];
  Fcopy(format, sizeof(format), flashFormat);
  format[sizeof(format) - 1] = '\0';

  va_list args;
  va_start(args, flashFormat);
  const bool published = mqttlog(format, args);
  va_end(args);
  return published;
}

bool mqttlog(const char* format, ...) {
  if (format == nullptr)
    return false;

  va_list args;
  va_start(args, format);
  const bool published = mqttlog(format, args);
  va_end(args);
  return published;
}

int log(const __FlashStringHelper* flashStr, ...)
{
  
  char str[FLASHLOGBUFFER];
  char temp[ARDBUFFER+1];
  int i, count=0, j=0;

  Fcopy(str, FLASHLOGBUFFER,flashStr);

  for(i=0; str[i]!='\0';i++)  if(str[i]=='%')  count++; //Evaluate number of arguments required to be printed

  if (count==0)
  {
    Serial.println(str);
    return 0;
  }
  va_list argv;
  va_start(argv, flashStr);
  for(i=0,j=0; str[i]!='\0';i++) //Iterate over formatting string
  {
    if(str[i]=='%')
    {
      //Clear buffer
      temp[j] = '\0'; 
      Serial.print(temp);
      j=0;
      temp[0] = '\0';
      
      //Process argument
      switch(str[++i])
      {
        case 'd': Serial.print(va_arg(argv, int));
                  break;
        case 'l': Serial.print(va_arg(argv, long));
                  break;
        case 'f': Serial.print(va_arg(argv, double));
                  break;
        case 'c': Serial.print((char)va_arg(argv, int));
                  break;
        case 's': Serial.print(va_arg(argv, const char *));
                  break;
        default:  ;
      };
    }
    else 
    {
      //Add to buffer
      temp[j] = str[i];
      j = (j+1)%ARDBUFFER;
      if(j==0)  //If buffer is full, empty buffer.
      {
        temp[ARDBUFFER] = '\0';
        Serial.print(temp);
        temp[0]='\0';
      }
    }
  };

  temp[j] = '\0'; 
  Serial.println(temp); //Print trailing newline
  va_end(argv);
  
  return count + 1; //Return number of arguments detected
}

int log(const char *str, ...)
{
  char temp[ARDBUFFER+1];
  int i, count=0, j=0;

  Serial.print(getDateTime());
  Serial.print(F("\t"));
  
  for(i=0; str[i]!='\0';i++)  if(str[i]=='%')  count++; //Evaluate number of arguments required to be printed

  if (count==0)
  {
    Serial.println(str);
    return 0;
  }
  va_list argv;
  va_start(argv, str);
  for(i=0,j=0; str[i]!='\0';i++) //Iterate over formatting string
  {
    if(str[i]=='%')
    {
      //Clear buffer
      temp[j] = '\0'; 
      Serial.print(temp);
      j=0;
      temp[0] = '\0';
      
      //Process argument
      switch(str[++i])
      {
        case 'd': Serial.print(va_arg(argv, int));
                  break;
        case 'l': Serial.print(va_arg(argv, long));
                  break;
        case 'f': Serial.print(va_arg(argv, double));
                  break;
        case 'c': Serial.print((char)va_arg(argv, int));
                  break;
        case 's': Serial.print(va_arg(argv, const char *));
                  break;
        default:  ;
      };
    }
    else 
    {
      //Add to buffer
      temp[j] = str[i];
      j = (j+1)%ARDBUFFER;
      if(j==0)  //If buffer is full, empty buffer.
      {
        temp[ARDBUFFER] = '\0';
        Serial.print(temp);
        temp[0]='\0';
      }
    }
  };

  temp[j] = '\0'; 
  Serial.println(temp); //Print trailing newline
  va_end(argv);
  
  return count + 1; //Return number of arguments detected
}

#undef ARDBUFFER
#endif
