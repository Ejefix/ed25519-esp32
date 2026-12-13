#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "driver/usb_serial_jtag.h"

#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_console.h"
#include "linenoise/linenoise.h"

#include "manufacturer_signature.h"

/*
 * Ed25519 — standalone board project.
 *
 * At boot it prints this board's manufacturer signature (for reference).
 * It then accepts a pair in the console: <deviceId|MAC> <signature 128 hex>
 * and verifies the signature with the manufacturer public key for that MAC.
 * It prints "valid" or "invalid".
 *
 * Input format (two fields separated by a space):
 *   75392978027992 c2ce6163...   — deviceId as a number
 *   d8:85:ac:cb:91:44 c2ce...    — MAC with colons
 *
 * Console: the built-in USB-Serial-JTAG (CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG);
 * lines are read through linenoise (the esp_console engine).
 */

namespace
{
    // Local deviceId: MAC as a little-endian uint64, as in get_mac_ESP().
    uint64_t ownDeviceId()
    {
        uint64_t mac = 0;
        esp_efuse_mac_get_default(reinterpret_cast<uint8_t *>(&mac));
        return mac;
    }

    int hexValue(char c)
    {
        if (c >= '0' && c <= '9')
        {
            return c - '0';
        }
        if (c >= 'a' && c <= 'f')
        {
            return c - 'a' + 10;
        }
        if (c >= 'A' && c <= 'F')
        {
            return c - 'A' + 10;
        }
        return -1;
    }

    // Parse 2*len hex characters into len bytes. True on success.
    bool parseHex(const char *text, uint8_t *out, size_t len)
    {
        if (std::strlen(text) != len * 2)
        {
            return false;
        }

        for (size_t i = 0; i < len; ++i)
        {
            const int hi = hexValue(text[i * 2]);
            const int lo = hexValue(text[i * 2 + 1]);

            if (hi < 0 || lo < 0)
            {
                return false;
            }

            out[i] = static_cast<uint8_t>((hi << 4) | lo);
        }

        return true;
    }

    // Parse a MAC (aa:bb:cc:dd:ee:ff) or a deviceId (number) into uint64.
    bool parseMacOrDeviceId(const char *text, uint64_t &out)
    {
        if (std::strchr(text, ':') != nullptr)
        {
            // Colon-separated MAC -> deviceId (bytes as a little-endian uint64).
            unsigned bytes[6] = {};

            if (std::sscanf(text, "%x:%x:%x:%x:%x:%x",
                            &bytes[0], &bytes[1], &bytes[2],
                            &bytes[3], &bytes[4], &bytes[5]) != 6)
            {
                return false;
            }

            out = 0;
            for (int i = 0; i < 6; ++i)
            {
                out |= static_cast<uint64_t>(bytes[i]) << (8 * i);
            }
            return true;
        }

        // As a number.
        char *end = nullptr;
        const unsigned long long value = std::strtoull(text, &end, 10);

        if (end == text || *end != '\0')
        {
            return false;
        }

        out = static_cast<uint64_t>(value);
        return true;
    }
} // namespace

extern "C" void app_main(void)
{
    // Load the baked-in manufacturer signature (device_signature.h).
    ManufacturerSignature::init();

    std::printf("[Ed25519] ready on core %d\n", static_cast<int>(xPortGetCoreID()));

    const uint64_t ownId = ownDeviceId();

    // Console: the esp_console engine (USB-Serial-JTAG), lines via linenoise.
    esp_console_repl_config_t replConfig = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    replConfig.prompt = "";
    replConfig.max_cmdline_length = 256;

    esp_console_dev_usb_serial_jtag_config_t devConfig =
        ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    esp_console_repl_t *repl = nullptr;

    if (esp_console_new_repl_usb_serial_jtag(&devConfig, &replConfig, &repl) != ESP_OK)
    {
        std::printf("[Ed25519] failed to create REPL\n");
    }

    // Drain leftovers from the previous session so they do not pollute the line.
    {
        uint8_t junk[64]{};

        while (usb_serial_jtag_read_bytes(junk, sizeof(junk), 0) > 0)
        {
        }
    }

    std::printf("\n[Ed25519] manufacturer signature verification\n");
    std::printf("[Ed25519] local signature (this board):\n");
    ManufacturerSignature::print();
    std::printf("[Ed25519] local deviceId: %llu\n", static_cast<unsigned long long>(ownId));
    std::printf("[Ed25519] Input format: <deviceId|MAC> <signature 128 hex>\n");
    std::printf("===================================================\n");

    for (;;)
    {
        char *line = linenoise("MAC signature: ");

        if (line == nullptr)
        {
            continue;
        }

        if (line[0] != '\0')
        {
            char macText[40]{};
            char sigText[160]{};

            if (std::sscanf(line, "%39s %159s", macText, sigText) != 2)
            {
                std::printf("[Ed25519] usage: <deviceId|MAC> <signature 128 hex>\n");
            }
            else
            {
                uint64_t targetId = 0;
                uint8_t signature[64]{};

                if (!parseMacOrDeviceId(macText, targetId))
                {
                    std::printf("[Ed25519] invalid MAC/deviceId: %s\n", macText);
                }
                else if (!parseHex(sigText, signature, sizeof(signature)))
                {
                    std::printf("[Ed25519] invalid signature: exactly 128 hex characters required\n");
                }
                else
                {
                    const bool ok = ManufacturerSignature::verifyForMac(targetId, signature) == Ed25519Result::Ok;
                    std::printf("[Ed25519] %s\n", ok ? "valid" : "invalid");
                }
            }
        }

        linenoiseFree(line);

        // After the answer, drain the input buffer (e.g. the \n after \r) so
        // nothing is left until the next input.
        {
            uint8_t junk[64]{};

            while (usb_serial_jtag_read_bytes(junk, sizeof(junk), 0) > 0)
            {
            }
        }
    }
}
