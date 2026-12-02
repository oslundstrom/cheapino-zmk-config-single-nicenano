#pragma once

/*
 * Like zmk_pm_soft_off(), but if a device refuses to suspend it records which
 * one (in RAM that survives a warm reboot) and reboots instead of leaving the
 * half in a half-suspended "zombie" state. The record is logged at next boot.
 * Does not return on success.
 */
void cheapino_soft_off(void);
