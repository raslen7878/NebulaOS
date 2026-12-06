with System;
with Interfaces; use Interfaces; -- لضمان رؤية Unsigned_32

package Safety_Monitor is

   MONITOR_MAGIC : constant Unsigned_32 := 16#53414645#;
   MAX_SENSORS   : constant Natural := 32;
   MAX_CHECKS    : constant Natural := 64;
   WATCHDOG_TIMEOUT_MS : constant Unsigned_32 := 5000;
   
   -- قمت بتغيير الأسماء لتجنب التكرار (Suffix _T)
   subtype Temp_T is Integer range -40 .. 150;
   subtype Volt_T is Integer range 0 .. 2000;
   subtype Freq_T is Integer range 0 .. 6000;
   subtype RPM_T  is Integer range 0 .. 6000;
   
   type Health_Status is (HEALTHY, WARNING, DEGRADED, CRITICAL, FAILED);
   type Check_Result is (CHECK_PASSED, CHECK_FAILED, CHECK_TIMEOUT);
   
   type Sensor_Reading is record
      Temperature  : Temp_T;
      Voltage      : Volt_T;
      Frequency    : Freq_T;
      Fan_Speed    : RPM_T;
      Timestamp_MS : Unsigned_32;
   end record;

   type Sensor_Table is array (1 .. MAX_SENSORS) of Sensor_Reading;
   
   type Safety_Check is record
      Check_ID       : Unsigned_32;
      Description    : String (1 .. 64);
      Threshold      : Integer;
      Last_Value     : Integer;
      Last_Result    : Check_Result;
      Consecutive_Failures : Natural;
   end record;

   type Check_Table is array (1 .. MAX_CHECKS) of Safety_Check;
   
   type Monitor_State is record
      Magic            : Unsigned_32 := MONITOR_MAGIC;
      Sensor_Count     : Natural := 0;
      Check_Count      : Natural := 0;
      Sensors          : Sensor_Table;
      Checks           : Check_Table;
      Overall_Health   : Health_Status := HEALTHY;
      Last_Update_MS   : Unsigned_32 := 0;
      Uptime_MS        : Unsigned_32 := 0;
      Total_Checks     : Unsigned_32 := 0;
      Total_Failures   : Unsigned_32 := 0;
   end record;
   
   procedure Initialize_Monitor (State : out Monitor_State);
   procedure Add_Sensor_Reading (State : in out Monitor_State; Reading : in Sensor_Reading);
   procedure Define_Check (State : in out Monitor_State; ID : in Unsigned_32; 
                          Desc : in String; Threshold : in Integer);
   procedure Run_All_Checks (State : in out Monitor_State);
   function Get_Overall_Health (State : Monitor_State) return Health_Status;
   function Is_System_Safe (State : Monitor_State) return Boolean;
   procedure Print_Status (State : Monitor_State);

   procedure Arm_Watchdog;
   procedure Pet_Watchdog;
   function Watchdog_Expired return Boolean;

private
   -- وضعناها هنا لتكون مرئية لملف الـ .adb
   Watchdog_Armed    : Boolean := False;
   Watchdog_Start_MS : Unsigned_32 := 0;
   function Get_Timestamp_MS return Unsigned_32;

end Safety_Monitor;
