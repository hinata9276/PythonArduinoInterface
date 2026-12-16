/* Servo/ESC controller with CLI
Designed by Yang Yang Lee
Created : 4th Mar 2026
Last modified : 4th Mar 2026

CLI command via UART
>servo (no parameters given, print current servo status)
>servo disarm (disarm servo)
>servo arm (arm servo, default 1000us pulse)
>servo <value> (turn servo to <value>us, 1000 to 2000us only, must be armed 1st, otherwise return error)
>temp (return CPU temperature)

e.g.:
>servo arm
>servo 1500
>servo disarm

Any invalid CLI inputs will throw an error and will not update the servo.

Description:
This is a demo of CLI (command line interface) for controlling servo via UART.
You can control the microcontroller as if you are using a Linux CLI. Despite some of the 
processing overhead, it is fun to have advanced control scheme on the microcontroller.
The command could be sent via serial monitor or any preprocessing method (e.g. Python and MATLAB)
as long as UART is concerned.
*/
#include <Servo.h>
#include <CPUTemp.h>

#ifndef SERVO_PIN
#define SERVO_PIN 3  // Specify the on which is your servo signal
#endif

//function prototyping
void recvWithEndMarker();
void parseData();
void checkParsedData();
int command_servo();

boolean newData = false;
String commands;
String args[4];
String vals[4];
const byte numChars = 32;
char receivedChars[numChars],messageFromPC[numChars];
unsigned short got_args, got_vals;

//command buffer
uint16_t servo_timing = 1000;
boolean servo_run = false;

//servo object initialization
Servo myservo;

//servo control
int16_t servo_timing_delta;
float iir_factor = 0.9;

void setup() {
  // put your setup code here, to run once:
  pinMode(2,OUTPUT);
  digitalWrite(2,HIGH); //block current from ESC
  pinMode(3,OUTPUT);
  digitalWrite(3,LOW); //prevent accidental pulse to ESC
  Serial.begin(115200);
  Serial.print("Start running...\n");
  print_home();
}

void loop() {
  process_CLI();  //check serial input
  if(servo_run){
    if(myservo.attached()){
      servo_timing_delta = abs(1000*(1+(float)myservo.read()/180) - servo_timing);
      //buffer outrunner momentum
      if(servo_timing_delta >=500){iir_factor = 0.99;}
      else if(servo_timing_delta >=250){iir_factor = 0.95;}
      else{iir_factor = 0.9;}
      myservo.writeMicroseconds(IIR(servo_timing,iir_factor));
    }
    else{
      myservo.attach(SERVO_PIN, 1000, 2000);
      myservo.writeMicroseconds(1000);
    }
  }
  else{
    if(myservo.attached()){
      myservo.writeMicroseconds(1000); //graceful deceleration
      delay(1000);
    }
    myservo.detach();
  }
  delay(20);
}

/*--------------------------------------------------*/
/*------------------- functions---------------------*/
/*--------------------------------------------------*/
int IIR(uint16_t servo_timing, float iir_factor){
  static int filtered = 1000; //local static variable to record the former value
  if(servo_timing > filtered){
    filtered = iir_factor*filtered + (1-iir_factor)*servo_timing;
  }
  else{// ignore IIR with reduced speed
    filtered = servo_timing;
  }
  return filtered;
}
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
  if(commands == "servo"){
    errors = command_servo();
  }
  //any other command
  else if(commands == "temp"){
    double tempC = temperature(1.1, -60);
    Serial.print(F("# MCU temp: "));
    Serial.print(tempC);
    Serial.println("degC");
    errors = 0;
  }
  else if(commands == "CLEAR"){}
  //no valid command found
  else{errors = 1;}
  switch(errors){
    case 1: Serial.println(F("Command not recognised."));break;
    case 2: Serial.println(F("Command has no valid input range!"));break;
    case 3: Serial.println(F("Command param not recognised!"));break;
    case 4: Serial.println(F("Value must be bigger than 1000!")); break;
    case 5: Serial.println(F("Parameters must be less than 2000!")); break;
    case 6: Serial.println(F("Only one mode of operation is allowed per command!")); break;
    case 7: Serial.println(F("Servo must be armed first!")); break;
    default: break; //continue if no error
  }
  print_home();
}
void print_help(){
  Serial.println(F("Commands available:"));
  Serial.println(F("- servo (print servo status)"));
  Serial.println(F("- servo help (this help menu)"));
  Serial.println(F("- servo arm (arm the servo)"));
  Serial.println(F("- servo disarm (disarm the servo)"));
  Serial.println(F("- servo pulse <value> (send <value>us pulse, must arm the servo 1st)"));
  Serial.println(F("- temp (return CPU temperature)"));
  Serial.println(F("Other commands will return invalid."));
}
void print_home(){
  Serial.print(F("Arduino:>")); 
}
int command_servo(){
  uint16_t servo_timing_buf;
  boolean servo_run_buf;
  float x1,x2;
  unsigned short args_count;
  int error = 0; //hypothesis
  int mode = 0; //check if user has called more than one mode of operation, in fixed point
  boolean skipCheck = 0; //restart the blinking if it is stopped
  //special case when no arguments are provided
  //
  if(got_args == 0){      //default print servo state
    if(servo_run){
      if(servo_timing == 1000){
        Serial.println(F("# The servo is armed."));
      }
      else{
        Serial.print(F("# Servo is running at "));
        Serial.print(servo_timing);
        Serial.println(F("us pulse."));
      }
    }
    else{
      Serial.println(F("# The servo is disarmed."));
    }
    skipCheck = 1;
    mode += 1;
  }
  //when got arguments, proceed to check them
  while(args_count != got_args){
    if(args[args_count] == "arm"){
      servo_timing_buf = 1000;
      servo_run_buf = true;
      mode += 1;
    }
    else if(args[args_count] == "disarm"){
      servo_run_buf = false;
      mode += 1;
    }
    else if(args[args_count] == "help"){
      print_help();
      skipCheck = 1;
      mode += 1;
    }
    else if(args[args_count] == "pulse"){
      if(got_vals == got_args){
        x1 = vals[args_count].toFloat();
        if(x1 < 1000){error = 4; break;}      //minimum
        else if(x1 > 2000){error = 5; break;}  //max 2ms 
        servo_timing_buf = (int)(x1);
        mode += 1;
      }
      else{error = 2;break;}
    }
    else{error = 3;break;}
    args_count++;
  }
  //after processing all command, execute if no error
  if(mode != 1){
    error = 6;
  }
  else if(!error){
    if(!skipCheck){
      if(servo_timing_buf >= 1000 && !servo_run){ //if disarmed and value is received
        error = 7;
      }
      else{
        servo_timing = servo_timing_buf;
        servo_run = servo_run_buf;
      }
    }
  }
  return error;
}

