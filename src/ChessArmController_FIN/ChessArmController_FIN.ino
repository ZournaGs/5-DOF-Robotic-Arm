#include <Servo.h>
#include <math.h>
#include <avr/pgmspace.h>

// Measured values
#define L1 6.824
#define L2 6.701
#define L3 18.40
#define Y -5.1
#define TOLERANCE 0.5
#define ARM_D 14.7//Real distance between arm's base and chessboard's starting square
#define HS 0.5//Length of the half square
// End measured values

//Stockfish move as a global
String move = "";

//Structs for decoding moves to coordinates
struct Point {
  double xc;//x of chessboard
  double yc;//y of chessboard
}p_in,p_fin;

struct Square{
  int col;
  int row;
}sq_in,sq_fin;

//Lookup table for the chessboard as Black
const Point Chessboard[8][8] PROGMEM = {
  // a1 - h1
  {
    {-12.2500, 22.96875}, {-9.1875, 22.96875},
    {-6.1250,  22.96875}, {-3.0625, 22.96875},
    { 0.0000,  22.96875}, { 3.0625, 22.96875},
    { 6.1250,  22.96875}, { 9.1875, 22.96875}
  },

  // a2 - h2
  {
    {-12.2500, 19.90625}, {-9.1875, 19.90625},
    {-6.1250,  19.90625}, {-3.0625, 19.90625},
    { 0.0000,  19.90625}, { 3.0625, 19.90625},
    { 6.1250,  19.90625}, { 9.1875, 19.90625}
  },

  // a3 - h3
  {
    {-12.2500, 16.84375}, {-9.1875, 16.84375},
    {-6.1250,  16.84375}, {-3.0625, 16.84375},
    { 0.0000,  16.84375}, { 3.0625, 16.84375},
    { 6.1250,  16.84375}, { 9.1875, 16.84375}
  },

  // a4 - h4
  {
    {-12.2500, 13.78125}, {-9.1875, 13.78125},
    {-6.1250,  13.78125}, {-3.0625, 13.78125},
    { 0.0000,  13.78125}, { 3.0625, 13.78125},
    { 6.1250,  13.78125}, { 9.1875, 13.78125}
  },

  // a5 - h5
  {
    {-12.2500, 10.71875}, {-9.1875, 10.71875},
    {-6.1250,  10.71875}, {-3.0625, 10.71875},
    { 0.0000,  10.71875}, { 3.0625, 10.71875},
    { 6.1250,  10.71875}, { 9.1875, 10.71875}
  },

  // a6 - h6
  {
    {-12.2500, 7.65625}, {-9.1875, 7.65625},
    {-6.1250,  7.65625}, {-3.0625, 7.65625},
    { 0.0000,  7.65625}, { 3.0625, 7.65625},
    { 6.1250,  7.65625}, { 9.1875, 7.65625}
  },

  // a7 - h7
  {
    {-12.2500, 4.59375}, {-9.1875, 4.59375},
    {-6.1250,  4.59375}, {-3.0625, 4.59375},
    { 0.0000,  4.59375}, { 3.0625, 4.59375},
    { 6.1250,  4.59375}, { 9.1875, 4.59375}
  },

  // a8 - h8
  {
    {-12.2500, 1.53125}, {-9.1875, 1.53125},
    {-6.1250,  1.53125}, {-3.0625, 1.53125},
    { 0.0000,  1.53125}, { 3.0625, 1.53125},
    { 6.1250,  1.53125}, { 9.1875, 1.53125}
  }
};


Servo servoA, servoB1, servoB2, servoC, servoD, servoF;

enum ServoName {
  SERVO_A,
  SERVO_B1,
  SERVO_B2,
  SERVO_C,
  SERVO_D,
  SERVO_F
};

class InvKin {
private:
  double thetas[3],omega;

public:

  double GetTheta1() {
    return thetas[0];
  }

  double GetTheta2() {
    return thetas[1];
  }

  double GetTheta3() {
    return thetas[2];
  }

  double GetOmega(){
    return omega;
  }

  double FindBestPhi(double x, double y) {
    const double PHI_MIN = -90.0;
    const double PHI_MAX = -10.0;
    const double STEP = 1;

    double result[3];

    for (double candidatePhi = PHI_MIN; candidatePhi <= PHI_MAX; candidatePhi += STEP) {
      /*Serial.print("Current phi: ");
      Serial.println(candidatePhi);*/

      if (CalculateThetasWithPhiTemp(x, y, candidatePhi, result)) {

        if (
          result[0] >= 0 && result[0] <= 180 &&
          result[1] >= 0 && result[1] <= 180 &&
          result[2] >= 0 && result[2] <= 180 
        ) {
          thetas[0] = result[0];
          thetas[1] = result[1];
          thetas[2] = result[2];
           Serial.print("x: ");
           Serial.print(x);
           Serial.print(", y: ");
           Serial.println(y);

          Serial.print("Best phi = ");
          Serial.println(candidatePhi);

          Serial.println("Real thetas:");
          PrintThetas();

          return candidatePhi;
        }
      }
    }

    Serial.println("No phi in range gives valid servo angles!");

    thetas[0] = 86;
    thetas[1] = 88;
    thetas[2] = 94;

    return -1;
  }

  bool CalculateThetasWithPhiTemp(double x, double y, double candidatePhi, double result[3]) {
    double phi_rad = deg2rad(candidatePhi);

    double C2 = (
      x * x + y * y - L1 * L1 - L2 * L2 + L3 * L3
      - 2 * L3 * (x * cos(phi_rad) + y * sin(phi_rad))
    ) / (2 * L1 * L2);

    //NOTE: If L1=L2 then the condition L1!=L2 && C1!=-1 should be checked
    if (C2 < -1.0 || C2 > 1.0) {
      return false;
    }

    C2 = constrain(C2, -1.0, 1.0);

    double S2 = -sqrt(1 - C2 * C2);

    double theta2 = rad2deg(atan2(S2, C2));

    double theta1 = rad2deg(atan2(
      (y - L3 * sin(phi_rad)) * (L1 + L2 * C2)
      - (x - L3 * cos(phi_rad)) * L2 * S2,

      (x - L3 * cos(phi_rad)) * (L1 + L2 * C2)
      + (y - L3 * sin(phi_rad)) * L2 * S2
    ));

    double theta3 = candidatePhi - (theta1 + theta2);
    double raw[3] = {theta1, theta2, theta3};
    if (!ForwardKinematicsCheck(x, y, raw)) {
      return false;
    }
    //DEBUG
    /*Serial.println("Theoretical angles:");
    Serial.print("theta1 = ");
    Serial.println(theta1);

    Serial.print("theta2 = ");
    Serial.println(theta2);

    Serial.print("theta3 = ");
    Serial.println(theta3);*/

    result[0] = ConvertAngle(theta1, 180);
    result[1] = ConvertAngle(theta2, 88);
    result[2] = ConvertAngle(theta3, 94);
    /*result[0]=180-theta1;
    result[1]=88-theta2;
    result[2]=90-theta3;*/

    //DEBUG
    /*Serial.println("Servo angles:");
    Serial.print("B1/B2 = ");
    Serial.println(result[0]);

    Serial.print("C = ");
    Serial.println(result[1]);

    Serial.print("D = ");
    Serial.println(result[2]);*/

    return true;
  }

  bool ForwardKinematicsCheck(double xr, double yr,double result[3]){
    double x,y,res[3];

    for(int i=0;i<3;i++){
      res[i]=deg2rad(result[i]);
    }

    x=L1*cos(res[0])+L2*cos(res[0]+res[1])+L3*cos(res[0]+res[1]+res[2]);
    y=L1*sin(res[0])+L2*sin(res[0]+res[1])+L3*sin(res[0]+res[1]+res[2]);
    


    if(abs(xr-x)<=TOLERANCE && abs(yr-y)<=TOLERANCE){
      return true;
    }else{
      return false;
    } 

  }
  double FindOmega(double z , double x){
    omega=rad2deg(atan2(z,x));
    omega=ConvertAngleRev(omega,91.7);
    if(omega>=0 && omega<=180){
      //DEBUG
      /*Serial.print("Omega is: ");
      Serial.println(omega);*/
      return omega;
    }else{
      //DEBUG
      /*Serial.print("Invalid omega equal to ");
      Serial.println(omega);*/
      return -1;
    }
  }
  

  double ConvertAngle(double angle, double offset) {
    return offset-angle ;
  }

  double ConvertAngleRev(double angle, double offset){
    return offset+angle;
  }

  double rad2deg(double rad) {
    return rad * 180.0 / M_PI;
  }

  double deg2rad(double deg) {
    return deg * M_PI / 180.0;
  }

  void PrintThetas() {
    for (int i = 0; i < 3; i++) {
      Serial.print(thetas[i]);
      if(i<2){
        Serial.print(", ");
      }
      
    }
  }
};



// Functions

void SetAngle(Servo &servo, double theta, ServoName name) {
  if (theta >= 0 && theta <= 180) {
    servo.write(theta);

    if (!(name == SERVO_B1 || name == SERVO_B2)) {
      delay(500);
    }
  } else {
    Serial.print("Servo ");
    Serial.print(name);
    Serial.println(" got invalid angle!");
  }
  delay(50);
}

void SetAngleSup(Servo &servo, double theta, ServoName name) {
  SetAngle(servo, 180 - theta, name);
}


void RestArm() {
  SetAngle(servoA, 90, SERVO_A);

  SetAngle(servoB1, 90, SERVO_B1);
  SetAngleSup(servoB2, 90, SERVO_B2);

  SetAngle(servoC, 80, SERVO_C);
  SetAngle(servoD, 136, SERVO_D);

  //SetAngle(servoF, 0, SERVO_F);
}

void GripOpen() {
  
  double currentAngle = servoF.read();

  while (currentAngle != 60) {
    if (currentAngle < 60) {
      currentAngle++;
    } else {
      currentAngle--;
    }

    servoF.write(currentAngle);
    delay(10);
  }
}

void GripClose() {
  double currentAngle = servoF.read();

  while (currentAngle != 10) {
    if (currentAngle < 10) {
      currentAngle++;
    } else {
      currentAngle--;
    }

    servoF.write(currentAngle);
    delay(10);
  }
}

bool Raise(){
  SetAngle(servoB1,86-30,SERVO_B1);
  //servoB2.write(180-90);
  SetAngleSup(servoB2,86-30,SERVO_B2);
  SetAngle(servoC,88+60,SERVO_C);
  SetAngle(servoD,76+60,SERVO_D);
  return true;
}

void SetPosition(InvKin &invkin) {
  SetAngle(servoA, invkin.GetOmega(), SERVO_A);
  SetAngle(servoB1, invkin.GetTheta1(), SERVO_B1);
  SetAngleSup(servoB2, invkin.GetTheta1(), SERVO_B2);
  SetAngle(servoC, invkin.GetTheta2(), SERVO_C);
  SetAngle(servoD, invkin.GetTheta3(), SERVO_D);
}

void SetPositionDF(InvKin &invkin) {
  SetAngle(servoD, invkin.GetTheta3(), SERVO_D);
  SetAngle(servoA, invkin.GetOmega(), SERVO_A);
  SetAngle(servoB1, invkin.GetTheta1(), SERVO_B1);
  SetAngleSup(servoB2, invkin.GetTheta1(), SERVO_B2);
  SetAngle(servoC, invkin.GetTheta2(), SERVO_C);
  
}

void GoTo(InvKin &invkin, double x , double z, double y){

  double bestPhi = invkin.FindBestPhi(x, y);//x=15...x=32,y=0->x=14...32,y=-3
  double omega = invkin.FindOmega(z, x);//z=9.1875...z=-12.25

    if (bestPhi != -1 && omega!= -1) {
      SetPosition(invkin);
      delay(1000);
    } else {
      Serial.println("Skipping movement for this position.");
    }

}

void GoToDF(InvKin &invkin, double x , double z, double y){

  double bestPhi = invkin.FindBestPhi(x, y);//x=15...x=32,y=0->x=14...32,y=-3
  double omega = invkin.FindOmega(z, x);//z=9.1875...z=-12.25

    if (bestPhi != -1 && omega!= -1) {
      SetPositionDF(invkin);
      delay(1000);
    } else {
      Serial.println("Skipping movement for this position.");
    }

}

bool SerialCom(){
  if (Serial.available()) {
    move = Serial.readStringUntil('\n');
    Serial.print("Arduino received: ");
    Serial.println(move);
    DecodeMove(move);
    return true; 
  }
  return false;
}

void DecodeMove(const String &mv){
  //Splitting into columns and rows and then directly indexing for the lookup table
  sq_in.col=mv[0]-'a';//col_a=0,...,col_h=7
  sq_in.row=mv[1]-'1';//row_1=0,...,row_8=7
  sq_fin.col=mv[2]-'a';
  sq_fin.row=mv[3]-'1';
  //Translating from the lookup table
  p_in=ReadPoint(sq_in);
  p_fin=ReadPoint(sq_fin);
  //Debug
  /*Serial.print("Point1:");
  Serial.println(p_in.xc);
  Serial.print(p_in.yc);
  Serial.print("Point2:");
  Serial.println(p_fin.xc);
  Serial.print(p_fin.yc);*/
}

 double FindHypotenuse(double z){
   //Calculate the distance between the arm's base and z coordinate 
   return sqrt(ARM_D*ARM_D+z*z);
 }

Point ReadPoint(const Square &square) {
  Point point;

  memcpy_P(
    &point,
    &Chessboard[square.row][square.col],
    sizeof(Point)
  );

  return point;
}

void ExecuteMove(const Point &point1, const Point &point2){
  InvKin invkin;
  // Always start with open hand
  GripOpen();
  delay(500);
  //Go to first point and grab
  GoTo(invkin,point1.yc+FindHypotenuse(point1.xc)-HS,point1.xc,Y-0.5);//xc->z,yc->x
  GripClose();
  delay(500);
  if(Raise()){
    //Go to second point and release
  //Drop it nicely
  GoTo(invkin,point2.yc+FindHypotenuse(point2.xc)-HS,point2.xc,Y+5.5);
  GoToDF(invkin,point2.yc+FindHypotenuse(point2.xc)-HS,point2.xc,Y+1.5);
  }
  GripOpen();
  delay(500);
  //Return
  Raise();
  RestArm();
  Serial.println("Enter next move: ");
}



void setup() {
  //Serial Communication start
  Serial.begin(9600);
  
  //Servo setup
  servoA.attach(3);
  servoB1.attach(4);
  servoB2.attach(5);
  servoC.attach(6);
  servoD.attach(7);
  servoF.attach(8);
  
  //Initiate starting position
  RestArm();

  delay(100);
  GripOpen();
  delay(100);
  GripClose();



  //Inverse Kinematics test
  /*InvKin invkin;
  GoTo(invkin,15,10);//x=15..32 when y=-1
  */

}

void loop() {
  if(SerialCom()){
    ExecuteMove(p_in,p_fin);
  }

}