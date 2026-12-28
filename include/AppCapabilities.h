#pragma once

// The app deliberately has a build-time touch capability, separate from a
// runtime probe. Button-only images must not retain the touch UI merely because
// the shared source tree also builds for Sticky.
#ifndef FLUIDEZ_APP_CAP_TOUCH
#error "Define FLUIDEZ_APP_CAP_TOUCH as 0 or 1 in the PlatformIO environment"
#endif

#if FLUIDEZ_APP_CAP_TOUCH != 0 && FLUIDEZ_APP_CAP_TOUCH != 1
#error "FLUIDEZ_APP_CAP_TOUCH must be 0 or 1"
#endif

#ifndef FLUIDEZ_APP_CAP_USB_DRIVE
#error "Define FLUIDEZ_APP_CAP_USB_DRIVE as 0 or 1 in the PlatformIO environment"
#endif

#if FLUIDEZ_APP_CAP_USB_DRIVE != 0 && FLUIDEZ_APP_CAP_USB_DRIVE != 1
#error "FLUIDEZ_APP_CAP_USB_DRIVE must be 0 or 1"
#endif

// Native simulator BoardConfig intentionally exposes only simulated runtime
// profiles, so keep this firmware-image identity available at the app layer.
#if defined(FREEINK_DEVICE_X4CLASSIC) && FREEINK_DEVICE_X4CLASSIC
#define FLUIDEZ_APP_DEVICE_X4CLASSIC 1
#else
#define FLUIDEZ_APP_DEVICE_X4CLASSIC 0
#endif

// Native simulator BoardConfig deliberately has no FREEINK_CAP_TOUCH macro.
// Firmware builds must keep the app and SDK capability selections in lockstep.
#if !defined(SIMULATOR)
#include <BoardConfig.h>
#if FLUIDEZ_APP_CAP_TOUCH != FREEINK_CAP_TOUCH
#error "FLUIDEZ_APP_CAP_TOUCH must match FREEINK_CAP_TOUCH"
#endif
#if FLUIDEZ_APP_CAP_USB_DRIVE != FREEINK_CAP_USB_MSC
#error "FLUIDEZ_APP_CAP_USB_DRIVE must match FREEINK_CAP_USB_MSC"
#endif
#endif

// News can download beside the running app only with a second core, PSRAM and an
// SD card that does not share its bus with the panel. Those are the boards that
// offer USB Drive; the others update News on a screen of its own.
#define FLUIDEZ_APP_BACKGROUND_NEWS FLUIDEZ_APP_CAP_USB_DRIVE
#if !defined(SIMULATOR) && FLUIDEZ_APP_BACKGROUND_NEWS && !defined(BOARD_HAS_PSRAM)
#error "FLUIDEZ_APP_BACKGROUND_NEWS needs PSRAM"
#endif

// Every button-only reader uses the full-screen menu and its bounded sample preview.
#define FLUIDEZ_APP_READER_SAMPLE_PREVIEW (!FLUIDEZ_APP_CAP_TOUCH)
