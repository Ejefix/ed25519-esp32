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
 * Ed25519 — автономный проект для платы.
 *
 * При старте выводит подпись производителя этой платы (для справки).
 * Затем в консоли принимает пару: <deviceId|MAC> <подпись 128 hex>
 * и проверяет подпись открытым ключом производителя для указанного MAC.
 * Выводит "верно" или "неверно".
 *
 * Формат строки (два поля через пробел):
 *   75392978027992 c2ce6163...   — deviceId числом
 *   d8:85:ac:cb:91:44 c2ce...    — MAC через двоеточия
 *
 * Консоль — встроенный USB-Serial-JTAG (CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG),
 * строки читаются через linenoise (движок esp_console).
 */

namespace
{
    // Свой deviceId: MAC как uint64 (little-endian), как в get_mac_ESP().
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

    // Разобрать 2*len hex-символов в len байт. true — успешно.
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

    // Разобрать MAC (aa:bb:cc:dd:ee:ff) или deviceId (число) в uint64.
    bool parseMacOrDeviceId(const char *text, uint64_t &out)
    {
        if (std::strchr(text, ':') != nullptr)
        {
            // MAC через двоеточия -> deviceId (байты как little-endian uint64).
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

        // Числом.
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
    // Загружаем вшитую подпись производителя (device_signature.h).
    ManufacturerSignature::init();

    const uint64_t ownId = ownDeviceId();

    // Консоль: движок esp_console (USB-Serial-JTAG), строки через linenoise.
    esp_console_repl_config_t replConfig = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    replConfig.prompt = "";
    replConfig.max_cmdline_length = 256;

    esp_console_dev_usb_serial_jtag_config_t devConfig =
        ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    esp_console_repl_t *repl = nullptr;

    if (esp_console_new_repl_usb_serial_jtag(&devConfig, &replConfig, &repl) != ESP_OK)
    {
        std::printf("CONSOLE: не удалось создать REPL\n");
    }

    // Сбросить остатки прошлой сессии из буфера ввода, чтобы они не попали в строку.
    {
        uint8_t junk[64]{};

        while (usb_serial_jtag_read_bytes(junk, sizeof(junk), 0) > 0)
        {
        }
    }

    std::printf("\n=== Ed25519: проверка подписи производителя ===\n");
    std::printf("своя подпись (этой платы):\n");
    ManufacturerSignature::print();
    std::printf("свой deviceId: %llu\n", static_cast<unsigned long long>(ownId));
    std::printf("Формат ввода: <deviceId|MAC> <подпись 128 hex>\n");
    std::printf("==============================================\n");

    for (;;)
    {
        char *line = linenoise("MAC подпись: ");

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
                std::printf("нужно: <deviceId|MAC> <подпись 128 hex>\n");
            }
            else
            {
                uint64_t targetId = 0;
                uint8_t signature[64]{};

                if (!parseMacOrDeviceId(macText, targetId))
                {
                    std::printf("неверный MAC/deviceId: %s\n", macText);
                }
                else if (!parseHex(sigText, signature, sizeof(signature)))
                {
                    std::printf("неверная подпись: нужно ровно 128 hex-символов\n");
                }
                else
                {
                    const bool ok = ManufacturerSignature::verifyForMac(targetId, signature);
                    std::printf("%s\n", ok ? "верно" : "неверно");
                }
            }
        }

        linenoiseFree(line);

        // После ответа очищаем строку ввода: убираем остатки (например, \n
        // после \r), чтобы ничего не висело в буфере до следующего ввода.
        {
            uint8_t junk[64]{};

            while (usb_serial_jtag_read_bytes(junk, sizeof(junk), 0) > 0)
            {
            }
        }
    }
}
