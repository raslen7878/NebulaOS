with System;
with Interfaces; use Interfaces;

package body Safety_Monitor is

   function Get_Timestamp_MS return Unsigned_32 is
   begin
      return 0; 
   end Get_Timestamp_MS;
   
   procedure Initialize_Monitor (State : out Monitor_State) is
   begin
      State.Magic          := MONITOR_MAGIC;
      State.Sensor_Count   := 0;
      State.Check_Count    := 0;
      State.Overall_Health := HEALTHY;
      State.Last_Update_MS := Get_Timestamp_MS;
      State.Total_Checks   := 0;
      State.Total_Failures := 0;
      
      for I in State.Sensors'Range loop
         State.Sensors(I) := (Temperature => 0, Voltage => 0, Frequency => 0, Fan_Speed => 0, Timestamp_MS => 0);
      end loop;
      
      for I in State.Checks'Range loop
         State.Checks (I).Check_ID := 0;
         State.Checks (I).Last_Result := CHECK_PASSED;
         State.Checks (I).Consecutive_Failures := 0;
         State.Checks (I).Description := (others => ' ');
      end loop;
   end Initialize_Monitor;
   
   procedure Add_Sensor_Reading (State : in out Monitor_State; Reading : in Sensor_Reading) is
   begin
      if State.Sensor_Count < MAX_SENSORS then
         State.Sensor_Count := State.Sensor_Count + 1;
         State.Sensors (State.Sensor_Count) := Reading;
         State.Last_Update_MS := Reading.Timestamp_MS;
      end if;
   end Add_Sensor_Reading;
   
   procedure Define_Check (State : in out Monitor_State; ID : in Unsigned_32; 
                          Desc : in String; Threshold : in Integer) is
   begin
      if State.Check_Count < MAX_CHECKS then
         State.Check_Count := State.Check_Count + 1;
         State.Checks (State.Check_Count).Check_ID := ID;
         State.Checks (State.Check_Count).Threshold := Threshold;
         State.Checks (State.Check_Count).Description := (others => ' ');
         declare
            L : constant Natural := Natural'Min(Desc'Length, 64);
         begin
            State.Checks (State.Check_Count).Description(1..L) := Desc(Desc'First .. Desc'First + L - 1);
         end;
      end if;
   end Define_Check;
   
   procedure Run_All_Checks (State : in out Monitor_State) is
   begin
      for I in 1 .. State.Check_Count loop
         State.Total_Checks := State.Total_Checks + 1;
         
         if State.Checks (I).Last_Value > State.Checks (I).Threshold then
            State.Checks (I).Last_Result := CHECK_FAILED;
            State.Checks (I).Consecutive_Failures := State.Checks (I).Consecutive_Failures + 1;
            State.Total_Failures := State.Total_Failures + 1;
         else
            State.Checks (I).Last_Result := CHECK_PASSED;
            State.Checks (I).Consecutive_Failures := 0;
         end if;
      end loop;
      
      if State.Total_Failures = 0 then State.Overall_Health := HEALTHY;
      elsif State.Total_Failures < 5 then State.Overall_Health := WARNING;
      else State.Overall_Health := CRITICAL;
      end if;
   end Run_All_Checks;
   
   function Get_Overall_Health (State : Monitor_State) return Health_Status is
   begin
      return State.Overall_Health;
   end Get_Overall_Health;

   function Is_System_Safe (State : Monitor_State) return Boolean is 
   begin
      return State.Overall_Health /= CRITICAL and State.Overall_Health /= FAILED;
   end Is_System_Safe;

   procedure Print_Status (State : Monitor_State) is begin null; end;
   
   procedure Arm_Watchdog is
   begin
      Watchdog_Armed := True;
      Watchdog_Start_MS := Get_Timestamp_MS;
   end Arm_Watchdog;
   
   procedure Pet_Watchdog is
   begin
      if Watchdog_Armed then Watchdog_Start_MS := Get_Timestamp_MS; end if;
   end Pet_Watchdog;
   
   function Watchdog_Expired return Boolean is
   begin
      return Watchdog_Armed and then (Get_Timestamp_MS - Watchdog_Start_MS >= WATCHDOG_TIMEOUT_MS);
   end Watchdog_Expired;

end Safety_Monitor;
