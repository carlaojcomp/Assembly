// SPDX-License-Identifier: GPL-2.0
/*
 * ESP32 Two-Button Mouse Kernel Driver
 *
 * Conexões ESP32:
 * - GPIO2  -> Botão Esquerdo (com pull-up interno)
 * - GPIO4  -> Botão Direito (com pull-up interno)
 * - GND    -> Terminal comum dos botões
 * - GPIO8  -> LED indicador (opcional)
 *
 * Compatível com: ESP32-S2, ESP32-S3 (com USB nativo)
 */

#include <linux/module.h>
#include <linux/hid.h>
#include <linux/input.h>
#include <linux/slab.h>
#include <linux/usb.h>
#include <linux/version.h>

/* ESP32 Vendor/Product IDs */
#define ESP32_VID           0x303A     /* Espressif Systems */
#define ESP32_S2_PID        0x1001     /* ESP32-S2 */
#define ESP32_S3_PID        0x0002     /* ESP32-S3 */
#define ESP32_C3_PID        0x1000     /* ESP32-C3 */

/* Driver information */
#define DRIVER_NAME         "esp32-mouse"
#define DRIVER_VERSION      "2.0"
#define DEVICE_NAME         "ESP32 Two-Button Mouse"

/* Button mapping (corresponde aos GPIOs no ESP32) */
#define ESP32_BTN_LEFT_BIT  0x01       /* GPIO2 - Bit 0 */
#define ESP32_BTN_RIGHT_BIT 0x02       /* GPIO4 - Bit 1 */
#define ESP32_LED_BIT       0x04       /* GPIO8 - Bit 2 (status LED) */

struct esp32_mouse_ctx {
    struct hid_device *hdev;
    struct input_dev *idev;
    bool connected;
    u16 product_id;
    u8 last_button_state;
    unsigned long last_event_time;
    spinlock_t lock;
};

/*
 * Decodificar dados do ESP32
 * Formato esperado: 1 byte
 * Bit 0: Botão Esquerdo (GPIO2)
 * Bit 1: Botão Direito (GPIO4)
 * Bit 2: LED Status (GPIO8) - apenas informativo
 */
static void esp32_decode_buttons(struct esp32_mouse_ctx *ctx, u8 raw_data)
{
    bool left_pressed, right_pressed;
    bool left_changed, right_changed;
    unsigned long flags;

    spin_lock_irqsave(&ctx->lock, flags);

    /* Extrair estado atual dos botões */
    left_pressed = !!(raw_data & ESP32_BTN_LEFT_BIT);
    right_pressed = !!(raw_data & ESP32_BTN_RIGHT_BIT);

    /* Detectar mudanças desde o último evento */
    left_changed = left_pressed != !!(ctx->last_button_state & ESP32_BTN_LEFT_BIT);
    right_changed = right_pressed != !!(ctx->last_button_state & ESP32_BTN_RIGHT_BIT);

    /* Atualizar estado */
    ctx->last_button_state = raw_data;
    ctx->last_event_time = jiffies;

    spin_unlock_irqrestore(&ctx->lock, flags);

    /* Reportar apenas se houve mudança */
    if (left_changed || right_changed) {
        input_report_key(ctx->idev, BTN_LEFT, left_pressed);
        input_report_key(ctx->idev, BTN_RIGHT, right_pressed);
        input_sync(ctx->idev);

        dev_dbg(&ctx->hdev->dev,
                "Buttons: L=%d R=%d (GPIO2=%d GPIO4=%d) Raw=0x%02x\n",
                left_pressed, right_pressed, left_pressed, right_pressed, raw_data);
    }
}

/*
 * Processar eventos HID raw do ESP32
 */
static int esp32_raw_event(struct hid_device *hdev, struct hid_report *report,
                           u8 *data, int size)
{
    struct esp32_mouse_ctx *ctx = hid_get_drvdata(hdev);

    /* Validações básicas */
    if (!ctx || !ctx->idev || !ctx->connected) {
        return 0;
    }

    if (size < 1) {
        dev_warn_ratelimited(&hdev->dev, "Dados insuficientes: %d bytes\n", size);
        return 0;
    }

    /* Processar primeiro byte como estado dos botões */
    esp32_decode_buttons(ctx, data[0]);

    return 0; /* Evento processado */
}

/*
 * Identificar modelo ESP32 baseado no PID
 */
static const char *esp32_get_model_name(u16 product_id)
{
    switch (product_id) {
        case ESP32_S2_PID:  return "ESP32-S2";
        case ESP32_S3_PID:  return "ESP32-S3";
        case ESP32_C3_PID:  return "ESP32-C3";
        default:            return "ESP32";
    }
}

/*
 * Probe - Dispositivo ESP32 conectado
 */
static int esp32_probe(struct hid_device *hdev, const struct hid_device_id *id)
{
    struct esp32_mouse_ctx *ctx;
    struct input_dev *idev;
    const char *model_name;
    int ret;

    model_name = esp32_get_model_name(hdev->product);

    dev_info(&hdev->dev, "%s Mouse conectado (VID:0x%04x PID:0x%04x)\n",
             model_name, hdev->vendor, hdev->product);

    /* Alocar contexto do driver */
    ctx = devm_kzalloc(&hdev->dev, sizeof(*ctx), GFP_KERNEL);
    if (!ctx) {
        dev_err(&hdev->dev, "Falha na alocação de memória\n");
        return -ENOMEM;
    }

    /* Inicializar contexto */
    ctx->hdev = hdev;
    ctx->product_id = hdev->product;
    ctx->connected = false;
    ctx->last_button_state = 0;
    ctx->last_event_time = jiffies;
    spin_lock_init(&ctx->lock);

    hid_set_drvdata(hdev, ctx);

    /* Parse do descriptor HID */
    ret = hid_parse(hdev);
    if (ret) {
        dev_err(&hdev->dev, "Falha no parse HID: %d\n", ret);
        return ret;
    }

    /*
     * Inicializar subsistema HID
     * Usar apenas HIDRAW para evitar conflito com drivers genéricos
     */
    ret = hid_hw_start(hdev, HID_CONNECT_HIDRAW);
    if (ret) {
        dev_err(&hdev->dev, "Falha no start HID: %d\n", ret);
        return ret;
    }

    /* Abrir comunicação com dispositivo */
    ret = hid_hw_open(hdev);
    if (ret) {
        dev_err(&hdev->dev, "Falha na abertura HID: %d\n", ret);
        goto err_hw_stop;
    }

    /* Criar dispositivo de input virtual */
    idev = devm_input_allocate_device(&hdev->dev);
    if (!idev) {
        dev_err(&hdev->dev, "Falha na alocação do input device\n");
        ret = -ENOMEM;
        goto err_hw_close;
    }

    /* Configurar propriedades do input device */
    snprintf(ctx->device_name, sizeof(ctx->device_name),
             "%s Mouse (GPIO2/GPIO4)", model_name);

    idev->name = ctx->device_name;
    idev->phys = hdev->phys;
    idev->uniq = hdev->uniq;

    /* IDs do dispositivo */
    idev->id.bustype = BUS_USB;
    idev->id.vendor = hdev->vendor;
    idev->id.product = hdev->product;
    idev->id.version = hdev->version;

    /* Definir device parent para integração com udev */
    idev->dev.parent = &hdev->dev;

    /* Capacidades do mouse - apenas botões */
    input_set_capability(idev, EV_KEY, BTN_LEFT);
    input_set_capability(idev, EV_KEY, BTN_RIGHT);

    /* Para modelos mais avançados, habilitar botão do meio */
    if (hdev->product == ESP32_S3_PID) {
        input_set_capability(idev, EV_KEY, BTN_MIDDLE);
    }

    /* Associar contexto ao input device */
    input_set_drvdata(idev, ctx);

    /* Registrar dispositivo no sistema */
    ret = input_register_device(idev);
    if (ret) {
        dev_err(&hdev->dev, "Falha no registro do input device: %d\n", ret);
        goto err_hw_close;
    }

    /* Finalizar inicialização */
    ctx->idev = idev;
    ctx->connected = true;

    dev_info(&hdev->dev,
             "✓ %s configurado com sucesso\n"
             "  GPIO2 (Botão Esquerdo) e GPIO4 (Botão Direito)\n"
             "  Input device: %s\n",
             model_name, idev->name);

    return 0;

    err_hw_close:
    hid_hw_close(hdev);
    err_hw_stop:
    hid_hw_stop(hdev);
    return ret;
}

/*
 * Remove - Dispositivo ESP32 desconectado
 */
static void esp32_remove(struct hid_device *hdev)
{
    struct esp32_mouse_ctx *ctx = hid_get_drvdata(hdev);

    if (ctx) {
        const char *model_name = esp32_get_model_name(ctx->product_id);

        /* Marcar como desconectado */
        ctx->connected = false;

        dev_info(&hdev->dev, "%s Mouse desconectado\n", model_name);
    }

    /* Fechar recursos HID */
    hid_hw_close(hdev);
    hid_hw_stop(hdev);

    /* devm_* cuida da liberação automática dos recursos */
}

/* Tabela de dispositivos ESP32 suportados */
static const struct hid_device_id esp32_mouse_ids[] = {
        /* ESP32-S2 com USB nativo */
        { HID_USB_DEVICE(ESP32_VID, ESP32_S2_PID) },

        /* ESP32-S3 com USB nativo */
        { HID_USB_DEVICE(ESP32_VID, ESP32_S3_PID) },

        /* ESP32-C3 com USB nativo */
        { HID_USB_DEVICE(ESP32_VID, ESP32_C3_PID) },

        /* ESP32 genérico */
        { HID_USB_DEVICE(ESP32_VID, 0x0001) },
        { HID_USB_DEVICE(ESP32_VID, 0x0003) },
        { HID_USB_DEVICE(ESP32_VID, 0x1000) },

        { /* Sentinel */ }
};
MODULE_DEVICE_TABLE(hid, esp32_mouse_ids);

/* Estrutura do driver HID */
static struct hid_driver esp32_mouse_driver = {
        .name = DRIVER_NAME,
        .id_table = esp32_mouse_ids,
        .probe = esp32_probe,
        .remove = esp32_remove,
        .raw_event = esp32_raw_event,
};

/* Registro automático do driver */
module_hid_driver(esp32_mouse_driver);

/* Informações do módulo */
MODULE_AUTHOR("ESP32 Mouse Driver Developer");
MODULE_DESCRIPTION("Kernel driver for ESP32 two-button mouse (GPIO2/GPIO4)");
MODULE_LICENSE("GPL");
MODULE_VERSION(DRIVER_VERSION);
MODULE_ALIAS("hid:esp32-mouse");