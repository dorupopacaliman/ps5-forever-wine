/*
 * PS5 title: one virtual USB DualSense on winebus.
 *
 * The device is hidraw-style: Windows programs (SDL's HIDAPI PS5 driver in
 * Wow.exe) see VID 054C / PID 0CE6 with the real USB report descriptor and
 * read its 64-byte input report 0x01 themselves.
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#if 0
#pragma makedep unix
#endif

#include "config.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ntstatus.h"
#define WIN32_NO_STATUS
#include "windef.h"
#include "winbase.h"
#include "winternl.h"
#include "ddk/hidtypes.h"

#include "wine/debug.h"

#include "unix_private.h"

WINE_DEFAULT_DEBUG_CHANNEL(hid);

#ifdef __PROSPERO__

/* Sony DualSense (CFI-ZCT1), USB interface 3, 273 bytes. */
static const BYTE dualsense_usb_descriptor[] =
{
    0x05, 0x01, 0x09, 0x05, 0xa1, 0x01, 0x85, 0x01, 0x09, 0x30, 0x09, 0x31, 0x09, 0x32, 0x09, 0x35,
    0x09, 0x33, 0x09, 0x34, 0x15, 0x00, 0x26, 0xff, 0x00, 0x75, 0x08, 0x95, 0x06, 0x81, 0x02, 0x06,
    0x00, 0xff, 0x09, 0x20, 0x95, 0x01, 0x81, 0x02, 0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07,
    0x35, 0x00, 0x46, 0x3b, 0x01, 0x65, 0x14, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x65, 0x00, 0x05,
    0x09, 0x19, 0x01, 0x29, 0x0f, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x0f, 0x81, 0x02, 0x06,
    0x00, 0xff, 0x09, 0x21, 0x95, 0x0d, 0x81, 0x02, 0x06, 0x00, 0xff, 0x09, 0x22, 0x15, 0x00, 0x26,
    0xff, 0x00, 0x75, 0x08, 0x95, 0x34, 0x81, 0x02, 0x85, 0x02, 0x09, 0x23, 0x95, 0x2f, 0x91, 0x02,
    0x85, 0x05, 0x09, 0x33, 0x95, 0x28, 0xb1, 0x02, 0x85, 0x08, 0x09, 0x34, 0x95, 0x2f, 0xb1, 0x02,
    0x85, 0x09, 0x09, 0x24, 0x95, 0x13, 0xb1, 0x02, 0x85, 0x0a, 0x09, 0x25, 0x95, 0x1a, 0xb1, 0x02,
    0x85, 0x20, 0x09, 0x26, 0x95, 0x3f, 0xb1, 0x02, 0x85, 0x21, 0x09, 0x27, 0x95, 0x04, 0xb1, 0x02,
    0x85, 0x22, 0x09, 0x40, 0x95, 0x3f, 0xb1, 0x02, 0x85, 0x80, 0x09, 0x28, 0x95, 0x3f, 0xb1, 0x02,
    0x85, 0x81, 0x09, 0x29, 0x95, 0x3f, 0xb1, 0x02, 0x85, 0x82, 0x09, 0x2a, 0x95, 0x09, 0xb1, 0x02,
    0x85, 0x83, 0x09, 0x2b, 0x95, 0x3f, 0xb1, 0x02, 0x85, 0x84, 0x09, 0x2c, 0x95, 0x3f, 0xb1, 0x02,
    0x85, 0x85, 0x09, 0x2d, 0x95, 0x02, 0xb1, 0x02, 0x85, 0xa0, 0x09, 0x2e, 0x95, 0x01, 0xb1, 0x02,
    0x85, 0xe0, 0x09, 0x2f, 0x95, 0x3f, 0xb1, 0x02, 0x85, 0xf0, 0x09, 0x30, 0x95, 0x3f, 0xb1, 0x02,
    0x85, 0xf1, 0x09, 0x31, 0x95, 0x3f, 0xb1, 0x02, 0x85, 0xf2, 0x09, 0x32, 0x95, 0x0f, 0xb1, 0x02,
    0x85, 0xf4, 0x09, 0x35, 0x95, 0x3f, 0xb1, 0x02, 0x85, 0xf5, 0x09, 0x36, 0x95, 0x03, 0xb1, 0x02,
    0xc0,
};
C_ASSERT(sizeof(dualsense_usb_descriptor) == 273);

/* The GPU parent owns scePad. The driver host exchanges complete USB
 * reports through its native parent channel. NULL output polls for input. */
extern void *__wine_ps5_get_vulkan_proc(const char *name);
static int (*exchange_report)(BYTE *input, const BYTE *output);
#define DS_IN_LEN 64
#define DS_OUT_LEN 48
#define DS_REPORT_INTERVAL_US 8000

struct ps5_dualsense
{
    struct unix_device unix_device;
};

static struct list event_queue = LIST_INIT(event_queue);
static struct ps5_dualsense *dualsense;
static int bus_stopping;
static int device_started;


static void put16(BYTE *p, int value)
{
    p[0] = value & 0xff;
    p[1] = (value >> 8) & 0xff;
}

static void put32(BYTE *p, unsigned int value)
{
    p[0] = value & 0xff;
    p[1] = (value >> 8) & 0xff;
    p[2] = (value >> 16) & 0xff;
    p[3] = (value >> 24) & 0xff;
}

static void dualsense_destroy(struct unix_device *iface)
{
}

static NTSTATUS dualsense_start(struct unix_device *iface)
{
    TRACE("virtual DualSense started\n");
    __atomic_store_n(&device_started, 1, __ATOMIC_RELEASE);
    return STATUS_SUCCESS;
}

static void dualsense_stop(struct unix_device *iface)
{
    __atomic_store_n(&device_started, 0, __ATOMIC_RELEASE);
}

static NTSTATUS dualsense_get_report_descriptor(struct unix_device *iface, BYTE *buffer,
                                                UINT length, UINT *out_length)
{
    *out_length = sizeof(dualsense_usb_descriptor);
    if (length < sizeof(dualsense_usb_descriptor)) return STATUS_BUFFER_TOO_SMALL;
    memcpy(buffer, dualsense_usb_descriptor, sizeof(dualsense_usb_descriptor));
    return STATUS_SUCCESS;
}

static void dualsense_set_output_report(struct unix_device *iface, HID_XFER_PACKET *packet,
                                        IO_STATUS_BLOCK *io)
{
    io->Information = 0;
    io->Status = STATUS_INVALID_PARAMETER;
    if (packet->reportId != 2 || packet->reportBufferLen != DS_OUT_LEN || packet->reportBuffer[0] != 2)
        return;
    if (exchange_report(NULL, packet->reportBuffer))
    {
        io->Status = STATUS_DEVICE_NOT_CONNECTED;
        return;
    }
    io->Information = packet->reportBufferLen;
    io->Status = STATUS_SUCCESS;
}

/* Feature replies carry the report ID in byte 0, as Linux hidraw returns them. */
static UINT build_feature_report(BYTE id, BYTE *data)
{
    switch (id)
    {
    case 0x05: /* calibration, 41 bytes */
    {
        static const short calibration[] =
        {
            0, 0, 0,                /* gyro pitch, yaw, roll bias */
            8640, -8640,            /* gyro pitch plus, minus */
            8640, -8640,            /* gyro yaw plus, minus */
            8640, -8640,            /* gyro roll plus, minus */
            540, 540,               /* gyro speed plus, minus */
            8192, -8192,            /* accel x plus, minus */
            8192, -8192,            /* accel y plus, minus */
            8192, -8192,            /* accel z plus, minus */
        };
        unsigned int i;
        memset(data, 0, 41);
        data[0] = id;
        for (i = 0; i < ARRAY_SIZE(calibration); ++i) put16(data + 1 + 2 * i, calibration[i]);
        return 41;
    }
    case 0x09: /* pairing info: Bluetooth address, little-endian, 20 bytes */
        memset(data, 0, 20);
        data[0] = id;
        data[1] = 0x01; data[2] = 0x00; data[3] = 0x00;
        data[4] = 0x5e; data[5] = 0x50; data[6] = 0x02;
        return 20;
    case 0x20: /* firmware info, 64 bytes */
        memset(data, 0, 64);
        data[0] = id;
        memcpy(data + 1, "Jun  1 2025", 11);
        memcpy(data + 12, "12:00:00", 8);
        put16(data + 20, 0x0003);       /* firmware type */
        put16(data + 22, 0x0001);       /* software series */
        put32(data + 24, 0x00000614);   /* hardware info */
        put32(data + 28, 0x01000630);   /* main firmware version */
        put16(data + 44, 0x0630);       /* update version */
        return 64;
    }
    return 0;
}

static void dualsense_get_feature_report(struct unix_device *iface, HID_XFER_PACKET *packet,
                                         IO_STATUS_BLOCK *io)
{
    BYTE data[64];
    UINT length = build_feature_report(packet->reportId, data);

    TRACE("feature report %#x length %u: %u bytes\n", packet->reportId, packet->reportBufferLen, length);
    if (!length)
    {
        io->Information = 0;
        io->Status = STATUS_INVALID_PARAMETER;
        return;
    }
    if (length > packet->reportBufferLen) length = packet->reportBufferLen;
    memcpy(packet->reportBuffer, data, length);
    io->Information = length;
    io->Status = STATUS_SUCCESS;
}

static void dualsense_set_feature_report(struct unix_device *iface, HID_XFER_PACKET *packet,
                                         IO_STATUS_BLOCK *io)
{
    TRACE("set feature report %#x length %u dropped\n", packet->reportId, packet->reportBufferLen);
    io->Information = packet->reportBufferLen;
    io->Status = STATUS_SUCCESS;
}

static const struct raw_device_vtbl dualsense_vtbl =
{
    dualsense_destroy,
    dualsense_start,
    dualsense_stop,
    dualsense_get_report_descriptor,
    dualsense_set_output_report,
    dualsense_get_feature_report,
    dualsense_set_feature_report,
};

static const struct device_desc dualsense_desc =
{
    .vid = 0x054c,
    .pid = 0x0ce6,
    .version = 0x0100,
    .input = 3,
    .uid = 0,
    .bus_type = BUS_TYPE_USB,
    .is_gamepad = FALSE, /* Keep winexinput from adding an IG_ device path. */
    .is_hidraw = TRUE,
    .manufacturer = u"Sony Interactive Entertainment",
    .product = u"DualSense Wireless Controller",
    .serialnumber = u"02505e000001",
};

NTSTATUS ps5_bus_init(void *args)
{
    struct device_desc desc = dualsense_desc;

    exchange_report = __wine_ps5_get_vulkan_proc("wineDualSenseExchange");
    if (!exchange_report) return STATUS_NOT_SUPPORTED;
    TRACE("args %p\n", args);
    __atomic_store_n(&bus_stopping, 0, __ATOMIC_RELEASE);
    if (!(dualsense = raw_device_create(&dualsense_vtbl, sizeof(*dualsense))))
        return STATUS_NO_MEMORY;
    if (!bus_event_queue_device_created(&event_queue, &dualsense->unix_device, &desc))
        return STATUS_NO_MEMORY;
    TRACE("virtual DualSense queued\n");
    return STATUS_SUCCESS;
}

NTSTATUS ps5_bus_wait(void *args)
{
    struct bus_event *result = args;
    BYTE report[DS_IN_LEN];

    /* cleanup previously returned event */
    bus_event_cleanup(result);

    while (!__atomic_load_n(&bus_stopping, __ATOMIC_ACQUIRE))
    {
        if (bus_event_queue_pop(&event_queue, result)) return STATUS_PENDING;
        usleep(DS_REPORT_INTERVAL_US);
        if (!__atomic_load_n(&device_started, __ATOMIC_ACQUIRE)) continue;
        if (exchange_report(report, NULL)) break;
        bus_event_queue_input_report(&event_queue, &dualsense->unix_device, report, sizeof(report));
    }

    TRACE("PS5 bus main loop exiting\n");
    bus_event_queue_destroy(&event_queue);
    return STATUS_SUCCESS;
}

NTSTATUS ps5_bus_stop(void *args)
{
    __atomic_store_n(&bus_stopping, 1, __ATOMIC_RELEASE);
    return STATUS_SUCCESS;
}

#endif /* __PROSPERO__ */
