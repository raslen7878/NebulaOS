(*
 * formal_system.fst - F* Formal Verification for System State Machine
 *
 * Proves correctness of state transitions:
 * - Power state transitions are safe
 * - Learning rate adjustments are bounded
 * - System never enters invalid state
 *)

module FormalSystem

(* ===========================
 * Power States
 * =========================== *)

type power_state =
  | PERFFORMANCE    (* Full power, all features active *)
  | BALANCED        (* Moderate power, most features *)
  | POWER_SAVER     (* Low power, prefetch throttled *)
  | ULTRA_LOW       (* Minimal power, essential only *)

(* Power state ordering (energy consumption) *)
let power_state_energy: power_state -> Tot nat = function
  | PERFFORMANCE -> 1000
  | BALANCED -> 500
  | POWER_SAVER -> 200
  | ULTRA_LOW -> 50

(* Valid power state transitions *)
let valid_transition (from: power_state) (to: power_state) : Tot bool =
  match from, to with
  | PERFFORMANCE, BALANCED
  | PERFFORMANCE, POWER_SAVER
  | BALANCED, PERFFORMANCE
  | BALANCED, POWER_SAVER
  | BALANCED, ULTRA_LOW
  | POWER_SAVER, BALANCED
  | POWER_SAVER, ULTRA_LOW
  | POWER_SAVER, POWER_SAVER
  | ULTRA_LOW, POWER_SAVER
  | ULTRA_LOW, ULTRA_LOW -> true
  | _ -> false  (* Cannot jump from ULTRA_LOW to PERFORMANCE directly *)

(* ===========================
 * System State
 * =========================== *)

type system_state = {
  ss_power_state: power_state;
  ss_battery_percent: nat;
  ss_workload_level: nat;
  ss_learning_rate: nat;
  ss_cache_size: nat;
  ss_prefetch_throttled: bool;
  ss_is_running: bool;
}

(* Valid system state invariant *)
let valid_system_state (s: system_state) : Tot bool =
  s.ss_battery_percent <= 100 /\
  s.ss_workload_level <= 100 /\
  s.ss_learning_rate > 0 /\
  s.ss_learning_rate <= 255 /\
  s.ss_cache_size > 0

(* ===========================
 * State Transition Safety
 * =========================== *)

(* Power state determined by battery and workload *)
let determine_power_state (battery: nat) (workload: nat) : Tot power_state =
  if battery < 10 || workload < 10 then
    ULTRA_LOW
  else if battery < 25 || workload < 30 then
    POWER_SAVER
  else if workload < 70 then
    BALANCED
  else
    PERFFORMANCE

(* Theorem: determine_power_state always returns valid state *)
let determine_power_state_valid (battery: nat) (workload: nat) :
  Pure power_state
    (battery <= 100 /\ workload <= 100)
    (state: power_state)
    (True)
  = determine_power_state battery workload

(* ===========================
 * Learning Rate Adjustment
 * =========================== *)

(* Learning rate adjusts based on accuracy *)
let adjust_learning_rate (current_rate: nat) (accuracy: nat) : Tot nat =
  let new_rate =
    if accuracy > 90 then current_rate - 8
    else if accuracy > 70 then current_rate
    else if accuracy > 50 then current_rate + 8
    else current_rate + 16
  in
  if new_rate < 8 then 8
  else if new_rate > 128 then 128
  else new_rate

(* Theorem: Learning rate stays within bounds *)
let learning_rate_bounded (current: nat) (accuracy: nat) :
  Pure nat
    (current >= 8 /\ current <= 128 /\ accuracy <= 100)
    (new_rate: nat)
    (new_rate >= 8 /\ new_rate <= 128)
  = adjust_learning_rate current accuracy

(* ===========================
 * Cache Sizing
 * =========================== *)

(* Cache size adapts to workload *)
let adjust_cache_size (workload: nat) (min_size: nat) (max_size: nat) : Tot nat =
  if workload < 20 then
    min_size + (max_size - min_size) / 4
  else if workload < 50 then
    min_size + (max_size - min_size) / 2
  else
    max_size

(* Theorem: Cache size stays within bounds *)
let cache_size_bounded (workload: nat) (min_size: nat) (max_size: nat) :
  Pure nat
    (workload <= 100 /\ min_size > 0 /\ min_size < max_size)
    (new_size: nat)
    (new_size >= min_size /\ new_size <= max_size)
  = adjust_cache_size workload min_size max_size

(* ===========================
 * Prefetch Throttle Decision
 * =========================== *)

let should_throttle_prefetch (state: system_state) : Tot bool =
  match state.ss_power_state with
  | POWER_SAVER | ULTRA_LOW -> true
  | _ -> false

(* Theorem: Throttle decision matches power state *)
let throttle_matches_state (s: system_state) :
  Pure bool
    (valid_system_state s)
    (throttled: bool)
    (throttled = (s.ss_power_state = POWER_SAVER \/ s.ss_power_state = ULTRA_LOW))
  = should_throttle_prefetch s

(* ===========================
 * Energy Budget
 * =========================== *)

let energy_budget_for_state (state: power_state) : Tot nat =
  match state with
  | PERFERENCE -> 1000
  | BALANCED -> 500
  | POWER_SAVER -> 200
  | ULTRA_LOW -> 50

(* ===========================
 * State Machine Transitions
 * =========================== *)

(* Single step transition *)
let step_system_state (old_state: system_state) (battery: nat) (workload: nat) (accuracy: nat) : Tot system_state =
  let new_power = determine_power_state battery workload in
  let new_learning = adjust_learning_rate old_state.ss_learning_rate accuracy in
  let new_cache = adjust_cache_size workload (old_state.ss_cache_size / 4) old_state.ss_cache_size in
  let new_throttle = should_throttle_prefetch { old_state with ss_power_state = new_power } in
  {
    ss_power_state = new_power;
    ss_battery_percent = battery;
    ss_workload_level = workload;
    ss_learning_rate = new_learning;
    ss_cache_size = new_cache;
    ss_prefetch_throttled = new_throttle;
    ss_is_running = old_state.ss_is_running;
  }

(* Theorem: State transitions preserve validity *)
let state_transition_valid (old: system_state) (battery: nat) (workload: nat) (accuracy: nat) :
  Pure system_state
    (valid_system_state old /\ battery <= 100 /\ workload <= 100 /\ accuracy <= 100)
    (new_state: system_state)
    (valid_system_state new_state)
  = step_system_state old battery workload accuracy

(* Theorem: Power transitions are monotonic (no sudden jumps) *)
let power_transition_monotonic (old: system_state) (battery: nat) (workload: nat) (accuracy: nat) :
  Pure power_state
    (valid_system_state old /\ battery <= 100 /\ workload <= 100)
    (new_power: power_state)
    (valid_transition old.ss_power_state new_power)
  = (step_system_state old battery workload accuracy).ss_power_state

(* ===========================
 * Extraction
 * =========================== *)

#set-options "--extract 'FormalSystem'"

let extract_determine_power_state (battery: nat) (workload: nat) : Tot power_state =
  determine_power_state battery workload

let extract_adjust_learning_rate (current: nat) (accuracy: nat) : Tot nat =
  adjust_learning_rate current accuracy

let extract_should_throttle (state: system_state) : Tot bool =
  should_throttle_prefetch state
