# NebulaOS - Bare Metal Operating System Makefile

# Toolchain
CROSS_COMPILE ?=
CC      = $(CROSS_COMPILE)gcc
AS      = $(CROSS_COMPILE)as
LD      = $(CROSS_COMPILE)ld
OBJCOPY = $(CROSS_COMPILE)objcopy

# Flags
CFLAGS  = -Wall -Wextra -m32 -ffreestanding -fno-stack-protector
CFLAGS += -fno-builtin -nostdlib -Os
CFLAGS += -fno-pie -no-pie
CFLAGS += -Iinclude

ASFLAGS = --32

LDFLAGS = -T linker.ld -nostdlib -no-pie

# Directories
BUILD_DIR = build

# Source files
KERNEL_SRCS = kernel/kernel.c kernel/vt.c
KERNEL_SRCS += kernel/sched/scheduler.c kernel/sched/scheduler_test.c
DRIVER_SRCS = drivers/vgacon.c drivers/keyboard.c
DRIVER_SRCS += drivers/serial.c drivers/framebuffer.c
DRIVER_SRCS += drivers/driver_manager.c drivers/driver_stub.c
DRIVER_SRCS += drivers/network_driver.c
DRIVER_SRCS += drivers/cpu.c
DRIVER_SRCS += drivers/disk/ata.c drivers/disk/fat32.c
DRIVER_SRCS += drivers/network.c
DRIVER_SRCS += drivers/ar9485.c
DRIVER_SRCS += drivers/pit.c
DRIVER_SRCS += drivers/motherboard.c
DRIVER_SRCS += drivers/bios.c
DRIVER_SRCS += drivers/mouse.c
DRIVER_SRCS += drivers/usb_mouse.c
LIB_SRCS = lib/fs.c lib/file_explorer.c fs/ext2.c lib/stdio.c lib/compiler_helpers.c
CORE_SRCS = core/system_integration.c core/ai_core.c core/hw_detect.c
CORE_SRCS += core/device_manager.c
CORE_SRCS += core/logging.c core/timer.c core/shell.c core/user.c core/desktop.c core/disk_fs.c
CORE_SRCS += core/smart_power_manager.c core/power_monitor.c core/ai_math_coprocessor.c core/ultra_fast_data_bridge.c core/app_manager.c core/system_info.c
CORE_SRCS += core/quantum_sleep_mode.c core/anti_gravity_cooling.c
CORE_SRCS += core/negative_charging_system.c
CORE_SRCS += core/dynamic_memory_manager.c core/multicore_ai_scheduler.c
CORE_SRCS += core/quantum_encryption.c core/teleportation_transfer.c core/time_dilation_mode.c
CORE_SRCS += core/data_bridge.c core/cpu_ram_bridge.c
CORE_SRCS += core/ram_monitor.c core/access_predictor.c core/ai_model_bridge.c core/smart_memory_system.c
CORE_SRCS += core/process_energy_tracker.c core/hibernation_manager.c core/acpi_driver.c
CORE_SRCS += core/power_predictor_lstm.c core/thermal_monitor.c core/security_attestation.c
CORE_SRCS += core/user_space.c core/memory_protection.c
ARCH_SRCS = arch/gdt.c arch/idt.c arch/pic.c arch/irq.c
ARCH_ASM = arch/gdt_idt.asm
BOOT_ASM = boot/boot.S
MM_SRCS = mm/memory.c
SYS_SRCS = sys/syscall.c
LOADER_SRCS = loader/elf.c

# Object files
KERNEL_OBJS = $(BUILD_DIR)/kernel.o $(BUILD_DIR)/vt.o $(BUILD_DIR)/page_fault.o $(BUILD_DIR)/process.o
KERNEL_OBJS += $(BUILD_DIR)/scheduler.o $(BUILD_DIR)/scheduler_test.o
DRIVER_OBJS = $(BUILD_DIR)/vgacon.o $(BUILD_DIR)/keyboard.o
DRIVER_OBJS += $(BUILD_DIR)/serial.o $(BUILD_DIR)/framebuffer.o
DRIVER_OBJS += $(BUILD_DIR)/driver_manager.o $(BUILD_DIR)/driver_stub.o
DRIVER_OBJS += $(BUILD_DIR)/network_driver.o $(BUILD_DIR)/nvidia_fb.o $(BUILD_DIR)/cpu.o
DRIVER_OBJS += $(BUILD_DIR)/ata.o $(BUILD_DIR)/fat32.o
DRIVER_OBJS += $(BUILD_DIR)/network.o $(BUILD_DIR)/ar9485.o $(BUILD_DIR)/pit.o $(BUILD_DIR)/motherboard.o $(BUILD_DIR)/bios.o $(BUILD_DIR)/mouse.o $(BUILD_DIR)/usb_mouse.o
LIB_OBJS = $(BUILD_DIR)/fs.o $(BUILD_DIR)/file_explorer.o $(BUILD_DIR)/ext2.o $(BUILD_DIR)/stdio.o $(BUILD_DIR)/compiler_helpers.o
CORE_OBJS = $(BUILD_DIR)/system_integration.o $(BUILD_DIR)/ai_core.o $(BUILD_DIR)/hw_detect.o
CORE_OBJS += $(BUILD_DIR)/device_manager.o
CORE_OBJS += $(BUILD_DIR)/logging.o $(BUILD_DIR)/timer.o $(BUILD_DIR)/shell.o $(BUILD_DIR)/user.o $(BUILD_DIR)/desktop.o $(BUILD_DIR)/disk_fs.o
CORE_OBJS += $(BUILD_DIR)/smart_power_manager.o $(BUILD_DIR)/power_monitor.o $(BUILD_DIR)/ai_math_coprocessor.o $(BUILD_DIR)/ultra_fast_data_bridge.o $(BUILD_DIR)/app_manager.o $(BUILD_DIR)/system_info.o
CORE_OBJS += $(BUILD_DIR)/quantum_sleep_mode.o $(BUILD_DIR)/anti_gravity_cooling.o
CORE_OBJS += $(BUILD_DIR)/negative_charging_system.o
CORE_OBJS += $(BUILD_DIR)/dynamic_memory_manager.o $(BUILD_DIR)/multicore_ai_scheduler.o
CORE_OBJS += $(BUILD_DIR)/quantum_encryption.o $(BUILD_DIR)/teleportation_transfer.o $(BUILD_DIR)/time_dilation_mode.o
CORE_OBJS += $(BUILD_DIR)/data_bridge.o $(BUILD_DIR)/cpu_ram_bridge.o
CORE_OBJS += $(BUILD_DIR)/ram_monitor.o $(BUILD_DIR)/access_predictor.o $(BUILD_DIR)/ai_model_bridge.o $(BUILD_DIR)/smart_memory_system.o $(BUILD_DIR)/formal_verification.o $(BUILD_DIR)/smart_memory_optimizations.o $(BUILD_DIR)/storage.o $(BUILD_DIR)/spinlock.o $(BUILD_DIR)/ramdisk.o $(BUILD_DIR)/vmm.o
CORE_OBJS += $(BUILD_DIR)/process_energy_tracker.o $(BUILD_DIR)/hibernation_manager.o $(BUILD_DIR)/acpi_driver.o
CORE_OBJS += $(BUILD_DIR)/power_predictor_lstm.o $(BUILD_DIR)/thermal_monitor.o $(BUILD_DIR)/security_attestation.o
CORE_OBJS += $(BUILD_DIR)/user_space.o $(BUILD_DIR)/memory_protection.o
ARCH_OBJS = $(BUILD_DIR)/gdt.o $(BUILD_DIR)/idt.o $(BUILD_DIR)/pic.o $(BUILD_DIR)/irq.o $(BUILD_DIR)/timer.o
ARCH_ASM_OBJS = $(BUILD_DIR)/gdt_idt.o $(BUILD_DIR)/context_switch.o
BOOT_ASM_OBJS = $(BUILD_DIR)/boot.o
BOOT_C_OBJS = $(BUILD_DIR)/multiboot.o
MM_OBJS = $(BUILD_DIR)/memory.o
SYS_OBJS = $(BUILD_DIR)/syscall.o $(BUILD_DIR)/ipc.o
SECURITY_OBJS = $(BUILD_DIR)/security_stubs.o
TEST_OBJS = $(BUILD_DIR)/unit_tests.o
LOADER_OBJS = $(BUILD_DIR)/elf.o
ALL_OBJS = $(BOOT_ASM_OBJS) $(BOOT_C_OBJS) $(KERNEL_OBJS) $(DRIVER_OBJS) $(LIB_OBJS) $(CORE_OBJS) $(SECURITY_OBJS) $(TEST_OBJS) $(ARCH_OBJS) $(ARCH_ASM_OBJS) $(MM_OBJS) $(SYS_OBJS) $(LOADER_OBJS)

# Targets
ELF_TARGET = $(BUILD_DIR)/nebula.elf
BIN_TARGET = $(BUILD_DIR)/nebula.bin

# Default target
all: $(BIN_TARGET)

# Build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)
	mkdir -p $(BUILD_DIR)/kernel
	mkdir -p $(BUILD_DIR)/drivers

# Compile kernel
$(BUILD_DIR)/kernel.o: kernel/kernel.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/vt.o: kernel/vt.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/page_fault.o: kernel/page_fault.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile drivers
$(BUILD_DIR)/vgacon.o: drivers/vgacon.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/keyboard.o: drivers/keyboard.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/serial.o: drivers/serial.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/framebuffer.o: drivers/framebuffer.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/driver_manager.o: drivers/driver_manager.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/driver_stub.o: drivers/driver_stub.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/network_driver.o: drivers/network_driver.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/nvidia_fb.o: drivers/nvidia_fb.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/cpu.o: drivers/cpu.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile disk drivers
$(BUILD_DIR)/ata.o: drivers/disk/ata.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/fat32.o: drivers/disk/fat32.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/network.o: drivers/network.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ar9485.o: drivers/ar9485.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/pit.o: drivers/pit.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/motherboard.o: drivers/motherboard.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/bios.o: drivers/bios.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/mouse.o: drivers/mouse.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/usb_mouse.o: drivers/usb_mouse.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile lib
$(BUILD_DIR)/fs.o: lib/fs.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/file_explorer.o: lib/file_explorer.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ext2.o: fs/ext2.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/stdio.o: lib/stdio.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/compiler_helpers.o: lib/compiler_helpers.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile core
$(BUILD_DIR)/system_integration.o: core/system_integration.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/device_manager.o: core/device_manager.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ai_core.o: core/ai_core.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/hw_detect.o: core/hw_detect.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/logging.o: core/logging.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/timer.o: core/timer.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/shell.o: core/shell.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/user.o: core/user.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/desktop.o: core/desktop.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/disk_fs.o: core/disk_fs.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/smart_power_manager.o: core/smart_power_manager.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/power_monitor.o: core/power_monitor.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ai_math_coprocessor.o: core/ai_math_coprocessor.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ultra_fast_data_bridge.o: core/ultra_fast_data_bridge.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/app_manager.o: core/app_manager.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/system_info.o: core/system_info.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/quantum_sleep_mode.o: core/quantum_sleep_mode.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/anti_gravity_cooling.o: core/anti_gravity_cooling.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/negative_charging_system.o: core/negative_charging_system.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/dynamic_memory_manager.o: core/dynamic_memory_manager.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/multicore_ai_scheduler.o: core/multicore_ai_scheduler.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/quantum_encryption.o: core/quantum_encryption.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/teleportation_transfer.o: core/teleportation_transfer.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/time_dilation_mode.o: core/time_dilation_mode.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/data_bridge.o: core/data_bridge.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/cpu_ram_bridge.o: core/cpu_ram_bridge.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile Smart Memory System
$(BUILD_DIR)/ram_monitor.o: core/ram_monitor.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/access_predictor.o: core/access_predictor.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ai_model_bridge.o: core/ai_model_bridge.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/smart_memory_system.o: core/smart_memory_system.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/smart_memory_optimizations.o: core/smart_memory_optimizations.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/formal_verification.o: core/formal_verification.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/storage.o: core/storage.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ramdisk.o: core/ramdisk.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/process.o: core/process.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ipc.o: core/ipc.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/vmm.o: core/vmm.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/user_space.o: core/user_space.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/memory_protection.o: core/memory_protection.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/spinlock.o: core/spinlock.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile network
$(BUILD_DIR)/net_stack.o: network/net_stack.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ethernet.o: network/ethernet.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/ip.o: network/ip.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/tcp.o: network/tcp.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile AI
$(BUILD_DIR)/neural_net.o: ai/neural_net.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile security
$(BUILD_DIR)/security_stubs.o: security/security_stubs.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/aes.o: security/aes.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile tests
$(BUILD_DIR)/unit_tests.o: tests/unit_tests.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile arch
$(BUILD_DIR)/gdt.o: arch/gdt.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/idt.o: arch/idt.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/pic.o: arch/pic.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/irq.o: arch/irq.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/gdt_idt.o: arch/gdt_idt.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@
	@echo "  [ASM]   $< -> $@"

# Compile memory management
$(BUILD_DIR)/memory.o: mm/memory.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile syscalls
$(BUILD_DIR)/syscall.o: sys/syscall.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile scheduler
$(BUILD_DIR)/scheduler.o: kernel/sched/scheduler.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/scheduler_test.o: kernel/sched/scheduler_test.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/context_switch.o: kernel/sched/context_switch.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@
	@echo "  [ASM]   $< -> $@"

$(BUILD_DIR)/boot.o: boot/boot.S | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/multiboot.o: boot/multiboot.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile ELF loader
$(BUILD_DIR)/elf.o: loader/elf.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Compile Null Loader
$(BUILD_DIR)/null_loader.o: loader/null_loader.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/null_decrypt.o: loader/null_decrypt.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/null_net_thread.o: loader/null_net_thread.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/null_cache.o: loader/null_cache.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/null_error.o: loader/null_error.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Link
$(ELF_TARGET): $(ALL_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^
	@echo "  [LD]    Linked -> $@"

# Convert to raw binary
$(BIN_TARGET): $(ELF_TARGET)
	$(OBJCOPY) -O binary $< $@
	@echo "  [BIN]   Created -> $@"
	@echo ""
	@echo "✓ NebulaOS build complete!"
	@echo "  ELF: $(ELF_TARGET)"
	@echo "  BIN: $(BIN_TARGET)"
	@echo ""
	@echo "File size: $$(wc -c < $(BIN_TARGET)) bytes"

# New advanced power management compilation rules
$(BUILD_DIR)/process_energy_tracker.o: core/process_energy_tracker.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/hibernation_manager.o: core/hibernation_manager.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/acpi_driver.o: core/acpi_driver.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/power_predictor_lstm.o: core/power_predictor_lstm.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/thermal_monitor.o: core/thermal_monitor.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

$(BUILD_DIR)/security_attestation.o: core/security_attestation.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "  [CC]    $< -> $@"

# Clean
clean:
	rm -rf $(BUILD_DIR)
	@echo "Cleaned."

# Test with QEMU
qemu: $(ELF_TARGET)
	@echo "Running NebulaOS in QEMU..."
	qemu-system-i386 -kernel $<

qemu-graphic: $(ELF_TARGET)
	@echo "Running NebulaOS in QEMU graphic mode..."
	qemu-system-i386 -kernel $<

# Help
help:
	@echo "NebulaOS Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  all          - Build nebula.bin (default)"
	@echo "  clean        - Remove build artifacts"
	@echo "  qemu         - Test with QEMU"
	@echo "  qemu-graphic - Test with QEMU in graphic mode"
	@echo "  help         - Show this help"

.PHONY: all clean qemu qemu-graphic help
