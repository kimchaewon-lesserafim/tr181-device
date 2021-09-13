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

#include "device.h"
#include "device_interface_stack.h"

#include <debug/sahtrace.h>

/**********************************************************
* Macro definitions
**********************************************************/

#define DEVICE_OBJECT_TO_SUBSCRIBE "InterfaceStack."
#define DEVICE_INTERFACE_STACK_OBJECT "Device.InterfaceStack."
#define DEVICE_LINK_EVENT "linkEvent"
#define DEVICE_UNLINK_EVENT "unlinkEvent"

//parameters in the interface stack object
#define DEVICE_INTERFACE_STACK_PARAM_ALIAS "Alias"
#define DEVICE_INTERFACE_STACK_PARAM_HIGHER_LAYER "HigherLayer"
#define DEVICE_INTERFACE_STACK_PARAM_LOWER_LAYER "LowerLayer"
#define DEVICE_INTERFACE_STACK_PARAM_HIGHER_ALIAS "HigherAlias"
#define DEVICE_INTERFACE_STACK_PARAM_LOWER_ALIAS "LowerAlias"

//parameters in the event
#define DEVICE_INTERFACE_STACK_EVENT_PARAM_ALIAS "Alias"
#define DEVICE_INTERFACE_STACK_EVENT_PARAM_HIGHER_LAYER "HigherLayer"
#define DEVICE_INTERFACE_STACK_EVENT_PARAM_LOWER_LAYER "LowerLayer"
#define DEVICE_INTERFACE_STACK_EVENT_PARAM_HIGHER_ALIAS "HigherAlias"
#define DEVICE_INTERFACE_STACK_EVENT_PARAM_LOWER_ALIAS "LowerAlias"

/**********************************************************
* Type definitions
**********************************************************/

/**********************************************************
* Variable declarations
**********************************************************/

/**********************************************************
* Function Prototypes
**********************************************************/

static void device_handle_interface_stack_event_link(UNUSED const char* const sig_name,
                                                     const amxc_var_t* const data,
                                                     UNUSED void* const priv);
static void device_handle_interface_stack_event_unlink(UNUSED const char* const sig_name,
                                                       const amxc_var_t* const data,
                                                       UNUSED void* const priv);

static amxd_status_t device_add_interface_stack(amxc_var_t* interface_stack);
static amxd_status_t device_remove_interface_stack(amxc_var_t* interface_stack);

/**********************************************************
* Functions
**********************************************************/

int device_subscribe_interface_stack(void) {

    int ret = -1;
    amxc_string_t expression_link;

    amxc_string_init(&expression_link, 0);
    ret = amxc_string_appendf(&expression_link, "notification in ['%s']", DEVICE_LINK_EVENT);
    if(ret != 0) {
        SAH_TRACEZ_ERROR(ME, "Failt to execute amxc_string_appendf");
        goto exit;
    }

    //subscribe to the link events
    ret = amxb_subscribe(device_get_ctx(), DEVICE_OBJECT_TO_SUBSCRIBE, amxc_string_get(&expression_link, 0), device_handle_interface_stack_event_link, NULL);
    if(ret == 0) {
        SAH_TRACEZ_INFO(ME, "Successfully subscribed to %s", DEVICE_OBJECT_TO_SUBSCRIBE);
    } else {
        SAH_TRACEZ_ERROR(ME, "Failt to subscribe to %s, exit error: %i", DEVICE_OBJECT_TO_SUBSCRIBE, ret);
        goto exit;
    }

    amxc_string_reset(&expression_link);
    ret = amxc_string_appendf(&expression_link, "notification in ['%s']", DEVICE_UNLINK_EVENT);
    if(ret != 0) {
        SAH_TRACEZ_ERROR(ME, "Failt to execute amxc_string_appendf");
        goto exit;
    }

    //subscribe to the unlink events
    ret = amxb_subscribe(device_get_ctx(), DEVICE_OBJECT_TO_SUBSCRIBE, amxc_string_get(&expression_link, 0), device_handle_interface_stack_event_unlink, NULL);
    if(ret == 0) {
        SAH_TRACEZ_INFO(ME, "Successfully subscribed to %s", DEVICE_OBJECT_TO_SUBSCRIBE);
    } else {
        SAH_TRACEZ_ERROR(ME, "Failt to subscribe to %s, exit error: %i", DEVICE_OBJECT_TO_SUBSCRIBE, ret);
    }

exit:
    amxc_string_clean(&expression_link);
    return ret;
}

static amxd_status_t device_add_interface_stack(amxc_var_t* interface_stack) {
    amxd_status_t status = amxd_status_unknown_error;
    amxd_trans_t trans;
    const cstring_t alias = GET_CHAR(interface_stack, DEVICE_INTERFACE_STACK_EVENT_PARAM_ALIAS);
    const cstring_t higer_layer = GET_CHAR(interface_stack, DEVICE_INTERFACE_STACK_EVENT_PARAM_HIGHER_LAYER);
    const cstring_t lower_layer = GET_CHAR(interface_stack, DEVICE_INTERFACE_STACK_EVENT_PARAM_LOWER_LAYER);
    const cstring_t higer_alias = GET_CHAR(interface_stack, DEVICE_INTERFACE_STACK_EVENT_PARAM_HIGHER_ALIAS);
    const cstring_t lower_alias = GET_CHAR(interface_stack, DEVICE_INTERFACE_STACK_EVENT_PARAM_LOWER_ALIAS);

    when_str_empty_status(alias, exit, status = amxd_status_parameter_not_found);
    when_str_empty_status(higer_layer, exit, status = amxd_status_parameter_not_found);
    when_str_empty_status(lower_layer, exit, status = amxd_status_parameter_not_found);
    when_str_empty_status(higer_alias, exit, status = amxd_status_parameter_not_found);
    when_str_empty_status(lower_alias, exit, status = amxd_status_parameter_not_found);

    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, DEVICE_INTERFACE_STACK_OBJECT);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_add_inst(&trans, 0, NULL);

    amxd_trans_set_value(cstring_t, &trans, DEVICE_INTERFACE_STACK_PARAM_ALIAS, alias);
    amxd_trans_set_value(cstring_t, &trans, DEVICE_INTERFACE_STACK_PARAM_HIGHER_LAYER, higer_layer);
    amxd_trans_set_value(cstring_t, &trans, DEVICE_INTERFACE_STACK_PARAM_LOWER_LAYER, lower_layer);
    amxd_trans_set_value(cstring_t, &trans, DEVICE_INTERFACE_STACK_PARAM_HIGHER_ALIAS, higer_alias);
    amxd_trans_set_value(cstring_t, &trans, DEVICE_INTERFACE_STACK_PARAM_LOWER_ALIAS, lower_alias);

    status = amxd_trans_apply(&trans, device_get_dm());
    amxd_trans_clean(&trans);
exit:
    if(status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to add interfacestack, exit error %d", (int) status);
    } else {
        SAH_TRACEZ_INFO(ME, "Successfully added interfacestack");
    }

    return status;
}

static amxd_status_t device_remove_interface_stack(amxc_var_t* interface_stack) {
    amxd_status_t status = amxd_status_unknown_error;
    amxd_trans_t trans;
    amxd_object_t* inst = NULL;
    const cstring_t alias = GET_CHAR(interface_stack, DEVICE_INTERFACE_STACK_EVENT_PARAM_ALIAS);

    when_str_empty_status(alias, exit, status = amxd_status_parameter_not_found);
    inst = amxd_dm_findf(device_get_dm(), "%s[%s == '%s'].", DEVICE_INTERFACE_STACK_OBJECT, DEVICE_INTERFACE_STACK_PARAM_ALIAS, alias);
    when_null_status(inst, exit, status = amxd_status_object_not_found);

    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, DEVICE_INTERFACE_STACK_OBJECT);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_del_inst(&trans, inst->index, NULL);

    status = amxd_trans_apply(&trans, device_get_dm());
    amxd_trans_clean(&trans);
exit:
    if(status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to remove interfacestack, exit error %d", (int) status);
    } else {
        SAH_TRACEZ_INFO(ME, "Successfully removed interfacestack");
    }

    return status;
}

static void device_handle_interface_stack_event_link(UNUSED const char* const sig_name,
                                                     const amxc_var_t* const data,
                                                     UNUSED void* const priv) {
    const amxc_llist_t* interface_stack_list = NULL;
    when_null(data, exit);

    //handle the link events
    interface_stack_list = amxc_var_constcast(amxc_llist_t, GET_ARG(data, DEVICE_LINK_EVENT));
    amxc_llist_for_each(it, interface_stack_list) {
        amxc_var_t* interface_stack = amxc_var_from_llist_it(it);
        device_add_interface_stack(interface_stack);
    }
exit:
    return;
}

static void device_handle_interface_stack_event_unlink(UNUSED const char* const sig_name,
                                                       const amxc_var_t* const data,
                                                       UNUSED void* const priv) {
    const amxc_llist_t* interface_stack_list = NULL;
    when_null(data, exit);

    //handle the unlink events
    interface_stack_list = amxc_var_constcast(amxc_llist_t, GET_ARG(data, DEVICE_UNLINK_EVENT));
    amxc_llist_for_each(it, interface_stack_list) {
        amxc_var_t* interface_stack = amxc_var_from_llist_it(it);
        device_remove_interface_stack(interface_stack);
    }
exit:
    return;
}
