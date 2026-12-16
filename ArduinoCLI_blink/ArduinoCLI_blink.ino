/*LED blinking with CLI
Designed by Yang Yang Lee
Created : 4th Mar 2026
Last modified : 4th Mar 2026

CLI command via UART
>blink (no parameters given, default blinking at 1Hz)
>blink stop (stop blinking)
>blink freq <value> (non-zero to 500Hz blinking)
>blink period <value> (1 to 60000 ms)
>blink pHigh <value> pLow <value> (custom period for high and low. Arguments can be reversed)
>temp (return CPU temperature)
*if the LED stops blinking, it will be restarted upon receiving a valid command.

e.g.:
>blink freq 10 (blink at 10Hz)
>blink pHigh 10 pLow 1000 (spot light style blinking, arguments can be out of order)
>blink stop (stop blinking after the LED turns off, i.e. suspend task)
>blink (start blinking again at default 1Hz frequency)

Any invalid CLI inputs will throw an error and will not update the current blinking task.

Description:
This is a demo of CLI (command line interface) for controlling LED blinking via UART.
You can control the microcontroller as if you are using a Linux CLI. Despite some of the 
processing overhead, it is fun to have advanced control scheme on the microcontroller.
The command could be sent via serial monitor or any preprocessing method (e.g. Python and MATLAB)
as long as UART is concerned.
*/
/* only apply for AVR microcontroller*/
#if defined(__AVR__)
  #include <CPUTemp.h>
#endif

#ifndef LED_BUILTIN
#define LED_BUILTIN 4  // Specify the on which is your LED
#endif

//function prototyping
void recvWithEndMarker();
void parseData();
void checkParsedData();
int command_blink();

boolean newData = false;
String commands;
String args[4];
String vals[4];
const byte numChars = 32;
char receivedChars[numChars],messageFromPC[numChars];
unsigned short got_args, got_vals;

//command buffer
uint32_t blink_delay_high = 500;
uint32_t blink_delay_low = 500;;
uint32_t blink_delay;
boolean blink_run = true;
short state = 0;

//timing buffer
uint32_t last_ms = millis();

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.print("Start running...\n");
  pinMode(LED_BUILTIN,OUTPUT);
  print_home();
}

void loop() {
  process_CLI();  //check serial input
  if(blink_run){
    state = 1 - state;  //flip state
    if(state){
      digitalWrite(LED_BUILTIN, HIGH); 
      blink_delay = blink_delay_high;
    }
    else{
      digitalWrite(LED_BUILTIN, LOW); 
      blink_delay = blink_delay_low;
    }
    last_ms = millis();
    while(millis()-last_ms < blink_delay){ //non-blocking delay
      process_CLI();  //check serial input
    }
  }
  else{
    if(state){
      digitalWrite(LED_BUILTIN, HIGH);
    }
    else{
      digitalWrite(LED_BUILTIN, LOW); // stop blinking
    }
  }
}

/*--------------------------------------------------*/
/*------------------- functions---------------------*/
/*--------------------------------------------------*/
void process_CLI(){
  recvWithEndMarker();
  if(newData){
    parseData();
    checkParsedData();
    newData=false;
  }
}
void recvWithEndMarker() {
  static byte ndx = 1;
  char endMarker = '\n';
  char rc;
  // if main USB serial got data
  while (Serial.available() > 0 && newData == false) {
    rc = Serial.read();
    if (rc != endMarker) {
      Serial.print(rc);
      if(ndx==1){receivedChars[0] = ' ';}   //purposely add space to the first char for tokenisation
      receivedChars[ndx] = rc;
      ndx++;
      if (ndx >= numChars) {                //safety to prevent array overflow
        ndx = numChars - 1;
      } 
    }
    else {
      Serial.print("\n"); 
      receivedChars[ndx] = '\0';            // terminate the string
      ndx = 1;
      newData = true;
    }
  }
}
void parseData() {
    // split the data into its parts
  char * strtokIndx; // this is used by strtok() as an index
  static unsigned short read_count = 0;
  int idx;
  strtokIndx = strtok(receivedChars," ,-");
  while(strtokIndx != NULL){
    strcpy(messageFromPC, strtokIndx);
    strtokIndx = strtok(NULL," ,");
    if(read_count==0){
      commands = String(messageFromPC);
      got_args = read_count;
      got_vals = read_count;
    }
    else if(read_count % 2 == 1){ //odd number store args
      idx = (read_count-1)/2;
      args[idx] = String(messageFromPC);
      got_args = idx + 1;
    }
    else{   //even number store vals
      idx = read_count/2 - 1;
      vals[idx] = String(messageFromPC);
      got_vals = idx + 1;
    }
    read_count++;
  }
  read_count = 0;
}
void checkParsedData(){
  int errors;
  if(commands == "blink"){
    errors = command_blink();
  }
  //any other command
  else if(commands == "temp"){
    #if defined(__AVR__)
      double tempC = temperature(1.1, -60);
      Serial.print(F("# MCU temp: "));
      Serial.print(tempC);
      Serial.println("degC");
    #elif defined(ESP32)
      Serial.println(F("# Temp reading not supported!"));
    #endif
    errors = 0;
  }
  //no valid command found
  else{errors = 1;}
  switch(errors){
    case 1: Serial.println(F("Command not recognised."));break;
    case 2: Serial.println(F("Command has no valid input range!"));break;
    case 3: Serial.println(F("Command param not recognised!"));break;
    case 4: Serial.println(F("Value must be bigger than zero!")); break;
    case 5: Serial.println(F("Parameters must be in range!")); break;
    case 6: Serial.println(F("Only one mode of operation is allowed per command!")); break;
    default: break; //continue if no error
  }
  print_home();
}
void print_help(){
  Serial.println(F("Commands available:"));
  Serial.println(F("- blink (default blink at 1Hz"));
  Serial.println(F("- blink stop (stop operation)"));
  Serial.println(F("- blink on (LED always on)"));
  Serial.println(F("- blink help (this help menu)"));
  Serial.println(F("- blink freq <value> (blink at a frequency, 1 to 500 Hz)"));
  Serial.println(F("- blink period <value> (blink at a period, 1 to 60000 ms)"));
  Serial.println(F("- blink pHigh <value> pLow <value> (blink at specific pattern, 1 to 60000 ms)"));
  Serial.println(F("- temp (return CPU temperature)"));
  Serial.println(F("Other commands will return invalid."));
}
void print_home(){
  Serial.print(F("Arduino:>")); 
}
int command_blink(){
  uint32_t blink_delay_high_buf, blink_delay_low_buf;
  float x1,x2;
  unsigned short args_count;
  int error = 0; //hypothesis
  int mode = 0; //check if user has called more than one mode of operation, in fixed point
  boolean skipCheck = 0; //restart the blinking if it is stopped
  //special case when no arguments are provided
  //
  if(got_args == 0){      //default blink at 1Hz
    blink_delay_high_buf = 500;
    blink_delay_low_buf = blink_delay_high_buf;
    mode += 2;
  }
  //when got arguments, proceed to check them
  while(args_count != got_args){
    if(args[args_count] == "stop"){
      blink_run = false;
      skipCheck = 1;
      state = 0;
      mode += 2;
    }
    else if(args[args_count] == "on"){
      blink_run = false;
      skipCheck = 1;
      state = 1;
      mode += 2;
    }
    else if(args[args_count] == "help"){
      print_help();
      skipCheck = 1;
      mode += 2;
    }
    else if(args[args_count] == "freq"){
      if(got_vals == got_args){
        x1 = vals[args_count].toFloat();
        if(x1 <= 0){error = 4; break;}        //prevent divide by zero
        else if(x1 > 500){error = 5; break;}  //min 1ms delay
        blink_delay_high_buf = (int)(500.0/x1);
        blink_delay_low_buf = blink_delay_high_buf;
        mode += 2;
      }
      else{error = 2;break;}
    }
    else if(args[args_count] == "period"){
      if(got_vals == got_args){
        x1 = vals[args_count].toFloat();
        //check range
        if(x1 < 1 || x1 > 60000){error = 5;break;}
        blink_delay_high_buf = (int)(x1);
        blink_delay_low_buf = blink_delay_high_buf;
        mode += 2;
      }
      else{error = 2;break;}
    }
    else if(args[args_count] == "pHigh"){
      if(got_vals == got_args){
        x1 = vals[args_count].toFloat();
        if(x1 < 1 || x1 > 60000){error = 5;break;}
        blink_delay_high_buf = (int)(x1);
        mode += 1;
      }
      else{error = 2;break;}
    }
    else if(args[args_count] == "pLow"){
      if(got_vals == got_args){
        x1 = vals[args_count].toFloat();
        if(x1 < 1 || x1 > 60000){error = 5;break;}
        blink_delay_low_buf = (int)(x1);
        mode += 1;
      }
      else{error = 2;break;}
    }
    else{error = 3;break;}
    args_count++;
  }
  //after processing all command, execute if no error
  if(mode != 2){
    error = 6;
  }
  else if(!error){
    blink_delay_high = blink_delay_high_buf;
    blink_delay_low = blink_delay_low_buf;
    if(!skipCheck){
      if(!blink_run){
        blink_run = true;
      }
    }
  }
  return error;
}

