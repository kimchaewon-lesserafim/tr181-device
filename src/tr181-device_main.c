/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2021 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

/**********************************************************
* Include files
**********************************************************/

#include <stdio.h>

#include "device.h"
#include "device_proxy_methods.h"
#include "device_interface_stack.h"

#include <debug/sahtrace.h>

/**********************************************************
* Macro definitions
**********************************************************/

/**********************************************************
* Type definitions
**********************************************************/

/**********************************************************
* Variable declarations
**********************************************************/

static device_app_t app;

/**********************************************************
* Function Prototypes
**********************************************************/

static int isdot(int c);
static int device_init(amxd_dm_t* dm, amxo_parser_t* parser);

/**********************************************************
* Functions
**********************************************************/

static int isdot(int c) {
    return (c == '.') ? 1 : 0;
}

static int device_init(amxd_dm_t* dm, amxo_parser_t* parser) {
    const char* config_po = GET_CHAR(&parser->config, "device-object");
    amxd_object_t* device_obj = NULL;

    app.dm = dm;
    app.parser = parser;
    app.ctx = amxb_be_who_has("Device");
    app.timeout = 5;

    amxc_string_init(&app.device_object, 0);
    amxc_string_setf(&app.device_object, "%s", config_po == NULL ? "Device" : config_po);
    amxc_string_trimr(&app.device_object, isdot);
    amxc_string_append(&app.device_object, ".", 1);

    device_obj = amxd_dm_findf(dm, "%s", device_get_device_object());

    amxd_object_change_function(device_obj, "_get", device_proxy_rpc_transl_path);
    amxd_object_change_function(device_obj, "_set", device_proxy_rpc_transl_path);
    amxd_object_change_function(device_obj, "_add", device_proxy_rpc_transl_data);
    amxd_object_change_function(device_obj, "_del", device_proxy_rpc_transl_path);
    amxd_object_change_function(device_obj, "_list", device_proxy_rpc);
    amxd_object_change_function(device_obj, "_describe", device_proxy_rpc_transl_data);
    amxd_object_change_function(device_obj, "_exec", device_proxy_rpc);

    return 0;
}

const char* device_get_device_object(void) {
    return amxc_string_get(&app.device_object, 0);
}

amxb_bus_ctx_t* device_get_ctx(void) {
    return app.ctx;
}

int device_get_timeout(void) {
    return app.timeout;
}

amxd_dm_t* device_get_dm(void) {
    return app.dm;
}

int _device_main(int reason,
                 amxd_dm_t* dm,
                 amxo_parser_t* parser) {
    int retval = 0;

    switch(reason) {
    case 0:     // START
        SAH_TRACEZ_INFO(ME, "**************************************");
        SAH_TRACEZ_INFO(ME, "*        tr181-device started        *");
        SAH_TRACEZ_INFO(ME, "**************************************");
        retval = device_init(dm, parser);
        device_subscribe_interface_stack();
        break;
    case 1:     // STOP
        app.dm = NULL;
        app.parser = NULL;
        app.ctx = NULL;
        amxc_string_clean(&app.device_object);
        SAH_TRACEZ_INFO(ME, "**************************************");
        SAH_TRACEZ_INFO(ME, "*        tr181-device stopped        *");
        SAH_TRACEZ_INFO(ME, "**************************************");
        break;
    }

    return retval;
}

