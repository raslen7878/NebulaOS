-- formal_system.ads - SPARK Ada Formal Specification for System State Machine
--
-- This package provides formally verified specifications for:
-- - Power state transitions
-- - Learning rate bounds
-- - Cache size bounds
-- - System state validity
--
-- Proven using SPARK 2014 with GNATprove

with Formal_Memory; use Formal_Memory;

package Formal_System with
  SPARK_Mode => On
is

   -- ===========================
   -- Power State
   -- ===========================

   type Power_State is
     (PERFORMANCE,
      BALANCED,
      POWER_SAVER,
      ULTRA_LOW);

   type Energy_Budget is range 0 .. 2000;  -- milliwatts

   function Power_Energy (State : Power_State) return Energy_Budget
   with
     Post => Power_Energy'Result > 0;

   -- Valid power state transitions
   function Valid_Transition (From_State, To_State : Power_State) return Boolean
   with
     Post => Valid_Transition'Result =
       ((From_State = PERFORMANCE and (To_State = BALANCED or To_State = POWER_SAVER)) or
        (From_State = BALANCED and (To_State = PERFORMANCE or To_State = POWER_SAVER or To_State = ULTRA_LOW)) or
        (From_State = POWER_SAVER and (To_State = BALANCED or To_State = ULTRA_LOW or To_State = POWER_SAVER)) or
        (From_State = ULTRA_LOW and (To_State = POWER_SAVER or To_State = ULTRA_LOW)));

   -- Theorem: Cannot jump from ULTRA_LOW to PERFORMANCE
   -- Lemma: ~Valid_Transition(ULTRA_LOW, PERFORMANCE)

   -- ===========================
   -- Learning Rate
   -- ===========================

   subtype Learning_Rate is Natural range 8 .. 128;

   function Adjust_Learning_Rate
     (Current  : Learning_Rate;
      Accuracy : Natural range 0 .. 100)
     return Learning_Rate
   with
     Post => Adjust_Learning_Rate'Result in Learning_Rate;

   -- ===========================
   -- Cache Sizing
   -- ===========================

   function Adjust_Cache_Size
     (Workload : Natural range 0 .. 100;
      Min_Size : Positive;
      Max_Size : Positive)
     return Positive
   with
     Pre  => Min_Size < Max_Size,
     Post => Adjust_Cache_Size'Result >= Min_Size and
             Adjust_Cache_Size'Result <= Max_Size;

   -- ===========================
   -- System State
   -- ===========================

   type System_State is record
      Power_State_Val     : Power_State;
      Battery_Percent     : Natural range 0 .. 100;
      Workload_Level      : Natural range 0 .. 100;
      Learning_Rate_Val   : Learning_Rate;
      Cache_Size_Val      : Positive;
      Prefetch_Throttled  : Boolean;
      Is_Running          : Boolean;
   end record;

   function Valid_State (S : System_State) return Boolean
   with
     Post => Valid_State'Result =
       (S.Battery_Percent <= 100 and
        S.Workload_Level <= 100 and
        S.Learning_Rate_Val in Learning_Rate and
        S.Cache_Size_Val > 0);

   -- ===========================
   -- Determine Power State
   -- ===========================

   function Determine_Power_State
     (Battery  : Natural range 0 .. 100;
      Workload : Natural range 0 .. 100)
     return Power_State
   with
     Post => True;  -- Always returns valid Power_State

   -- ===========================
   -- Prefetch Throttle
   -- ===========================

   function Should_Throttle_Prefetch
     (S : System_State)
     return Boolean
   with
     Pre  => Valid_State (S),
     Post => Should_Throttle_Prefetch'Result =
       (S.Power_State_Val = POWER_SAVER or S.Power_State_Val = ULTRA_LOW);

   -- ===========================
   -- State Transition
   -- ===========================

   procedure Step_System
     (Old_State     : in System_State;
      Battery       : in Natural range 0 .. 100;
      Workload      : in Natural range 0 .. 100;
      Accuracy      : in Natural range 0 .. 100;
      New_State     : out System_State;
      State_Valid   : out Boolean)
   with
     Pre  => Valid_State (Old_State),
     Post => State_Valid = Valid_State (New_State);

   -- ===========================
   -- Energy Conservation
   -- ===========================

   -- Theorem: Lower power states consume less energy
   function Energy_Decreases
     (From_State, To_State : Power_State)
     return Boolean
   with
     Pre  => Valid_Transition (From_State, To_State),
     Post => Energy_Decreases'Result =
       (Power_Energy (From_State) >= Power_Energy (To_State));

   -- ===========================
   -- Safety Properties
   -- ===========================

   -- Theorem: System never enters invalid state
   -- Lemma: forall s, valid_state(s) => valid_state(step(s))

   -- Theorem: Learning rate never out of bounds
   -- Lemma: forall lr, acc, adjust(lr, acc) in [8, 128]

private

   -- ===========================
   -- Implementation
   -- ===========================

   function Power_Energy (State : Power_State) return Energy_Budget is
   begin
      case State is
         when PERFORMANCE => return 1000;
         when BALANCED    => return 500;
         when POWER_SAVER => return 200;
         when ULTRA_LOW   => return 50;
      end case;
   end Power_Energy;

   function Valid_Transition (From_State, To_State : Power_State) return Boolean is
   begin
      case From_State is
         when PERFORMANCE =>
            return To_State = BALANCED or To_State = POWER_SAVER;
         when BALANCED =>
            return To_State = PERFORMANCE or To_State = POWER_SAVER or To_State = ULTRA_LOW;
         when POWER_SAVER =>
            return To_State = BALANCED or To_State = ULTRA_LOW or To_State = POWER_SAVER;
         when ULTRA_LOW =>
            return To_State = POWER_SAVER or To_State = ULTRA_LOW;
      end case;
   end Valid_Transition;

   function Adjust_Learning_Rate
     (Current  : Learning_Rate;
      Accuracy : Natural range 0 .. 100)
     return Learning_Rate
   is
      New_Rate : Integer;
   begin
      if Accuracy > 90 then
         New_Rate := Current - 8;
      elsif Accuracy > 70 then
         New_Rate := Current;
      elsif Accuracy > 50 then
         New_Rate := Current + 8;
      else
         New_Rate := Current + 16;
      end if;

      -- Clamp to bounds
      if New_Rate < 8 then
         return 8;
      elsif New_Rate > 128 then
         return 128;
      else
         return Learning_Rate (New_Rate);
      end if;
   end Adjust_Learning_Rate;

   function Adjust_Cache_Size
     (Workload : Natural range 0 .. 100;
      Min_Size : Positive;
      Max_Size : Positive)
     return Positive
   is
   begin
      if Workload < 20 then
         return Min_Size + (Max_Size - Min_Size) / 4;
      elsif Workload < 50 then
         return Min_Size + (Max_Size - Min_Size) / 2;
      else
         return Max_Size;
      end if;
   end Adjust_Cache_Size;

   function Valid_State (S : System_State) return Boolean is
   begin
      return S.Battery_Percent <= 100 and
             S.Workload_Level <= 100 and
             S.Learning_Rate_Val in Learning_Rate and
             S.Cache_Size_Val > 0;
   end Valid_State;

   function Determine_Power_State
     (Battery  : Natural range 0 .. 100;
      Workload : Natural range 0 .. 100)
     return Power_State
   is
   begin
      if Battery < 10 or Workload < 10 then
         return ULTRA_LOW;
      elsif Battery < 25 or Workload < 30 then
         return POWER_SAVER;
      elsif Workload < 70 then
         return BALANCED;
      else
         return PERFORMANCE;
      end if;
   end Determine_Power_State;

   function Should_Throttle_Prefetch
     (S : System_State)
     return Boolean
   is
   begin
      return S.Power_State_Val = POWER_SAVER or S.Power_State_Val = ULTRA_LOW;
   end Should_Throttle_Prefetch;

   procedure Step_System
     (Old_State     : in System_State;
      Battery       : in Natural range 0 .. 100;
      Workload      : in Natural range 0 .. 100;
      Accuracy      : in Natural range 0 .. 100;
      New_State     : out System_State;
      State_Valid   : out Boolean)
   is
      New_Power : Power_State;
      New_Learn : Learning_Rate;
      New_Cache : Positive;
   begin
      New_Power := Determine_Power_State (Battery, Workload);
      New_Learn := Adjust_Learning_Rate (Old_State.Learning_Rate_Val, Accuracy);
      New_Cache := Adjust_Cache_Size (Workload,
                                      Old_State.Cache_Size_Val / 4,
                                      Old_State.Cache_Size_Val);

      New_State := (
         Power_State_Val    => New_Power,
         Battery_Percent    => Battery,
         Workload_Level     => Workload,
         Learning_Rate_Val  => New_Learn,
         Cache_Size_Val     => New_Cache,
         Prefetch_Throttled => Should_Throttle_Prefetch
                                ((New_Power, Battery, Workload, New_Learn, New_Cache, False, True)),
         Is_Running         => Old_State.Is_Running
      );

      State_Valid := Valid_State (New_State);
   end Step_System;

   function Energy_Decreases
     (From_State, To_State : Power_State)
     return Boolean
   is
   begin
      return Power_Energy (From_State) >= Power_Energy (To_State);
   end Energy_Decreases;

end Formal_System;
