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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "device.h"
#include "device_proxy_methods.h"

static void device_proxy_reply_transl_path(amxc_var_t* proxy_ret, amxc_var_t* orig_ret) {
    amxc_var_t* orig = GETI_ARG(orig_ret, 0);
    amxc_string_t proxy_path;
    const char* proxy_obj = device_get_device_object();


    amxc_var_set_type(proxy_ret, amxc_var_type_of(orig));

    amxc_string_init(&proxy_path, 256);

    amxc_var_for_each(reply_item, orig) {
        const char* key = amxc_var_key(reply_item);
        const char* proxy_key = NULL;
        if(key == NULL) {
            amxc_string_setf(&proxy_path, "%s%s", proxy_obj, GET_CHAR(reply_item, NULL));
            amxc_var_set(cstring_t, reply_item, amxc_string_get(&proxy_path, 0));
            amxc_var_set_index(proxy_ret, -1, reply_item, AMXC_VAR_FLAG_DEFAULT);
        } else {
            amxc_string_setf(&proxy_path, "%s%s", proxy_obj, key);
            proxy_key = amxc_string_get(&proxy_path, 0);
            amxc_var_set_key(proxy_ret, proxy_key, reply_item, AMXC_VAR_FLAG_DEFAULT);
        }
    }

    amxc_string_clean(&proxy_path);
}

static void device_proxy_reply_transl_data(amxc_var_t* data) {
    amxc_var_t* object = GET_ARG(data, "object");
    amxc_var_t* path = GET_ARG(data, "path");
    const char* proxy_obj = device_get_device_object();

    amxc_string_t proxy_path;
    amxc_string_init(&proxy_path, 128);

    amxc_string_setf(&proxy_path, "%s%s", proxy_obj, GET_CHAR(object, NULL));
    amxc_var_set(cstring_t, object, amxc_string_get(&proxy_path, 0));

    amxc_string_setf(&proxy_path, "%s%s", proxy_obj, GET_CHAR(path, NULL));
    amxc_var_set(cstring_t, path, amxc_string_get(&proxy_path, 0));

    amxc_string_clean(&proxy_path);
}

static char* device_proxy_rpc_build_path(amxd_path_t* path) {
    char* new_path = NULL;
    amxc_string_t proxy_path;
    amxc_string_init(&proxy_path, 128);

    amxc_string_setf(&proxy_path, "%s.", amxd_path_get(path, 0));

    if(amxd_path_get_param(path) != NULL) {
        amxc_string_appendf(&proxy_path, "%s", amxd_path_get_param(path));
    }

    new_path = amxc_string_take_buffer(&proxy_path);
    amxc_string_clean(&proxy_path);

    return new_path;
}

static void device_proxy_rpc_done_transl_path(UNUSED const amxb_bus_ctx_t* bus_ctx,
                                              amxb_request_t* request,
                                              int status,
                                              void* priv) {
    uint64_t* call_id = (uint64_t*) priv;
    amxc_var_t rv;

    amxc_var_init(&rv);

    device_proxy_reply_transl_path(&rv, request->result);
    amxd_function_deferred_done(*call_id, (amxd_status_t) status, NULL, &rv);

    amxc_var_clean(&rv);
    amxb_close_request(&request);
    free(call_id);
}

static void device_proxy_rpc_done_transl_data(UNUSED const amxb_bus_ctx_t* bus_ctx,
                                              amxb_request_t* request,
                                              int status,
                                              void* priv) {
    uint64_t* call_id = (uint64_t*) priv;
    amxc_var_t* ret = GETI_ARG(request->result, 0);

    device_proxy_reply_transl_data(ret);
    amxd_function_deferred_done(*call_id, (amxd_status_t) status, NULL, ret);

    amxb_close_request(&request);
    free(call_id);
}

static void device_proxy_rpc_done(UNUSED const amxb_bus_ctx_t* bus_ctx,
                                  amxb_request_t* request,
                                  int status,
                                  void* priv) {
    uint64_t* call_id = (uint64_t*) priv;
    amxc_var_t* ret = GETI_ARG(request->result, 0);

    amxd_function_deferred_done(*call_id, (amxd_status_t) status, NULL, ret);

    amxb_close_request(&request);
    free(call_id);
}

static void device_proxy_rpc_cancel(UNUSED uint64_t call_id, void* const priv) {
    amxb_request_t* request = (amxb_request_t*) priv;
    uint64_t* pcallid = (uint64_t*) request->priv;

    amxb_close_request(&request);
    free(pcallid);
}

static amxd_status_t device_proxy_rpc_forward(amxd_function_t* func,
                                              amxc_var_t* args,
                                              amxc_var_t* ret,
                                              amxb_be_done_cb_fn_t done_fn) {
    amxd_status_t retval = amxd_status_object_not_found;
    amxc_var_t* rel_path_var = GET_ARG(args, "rel_path");
    const char* rel_path = GET_CHAR(rel_path_var, NULL);
    const char* fname = amxd_function_get_name(func);
    char* robj = NULL;
    amxb_bus_ctx_t* bus_ctx = NULL;
    amxd_path_t path;

    amxd_path_init(&path, NULL);

    amxd_path_setf(&path, false, "%s", rel_path);
    robj = amxd_path_get_first(&path, true);
    bus_ctx = amxb_be_who_has(robj);

    if(bus_ctx != NULL) {
        amxb_request_t* request = NULL;
        uint64_t* call_id = (uint64_t*) calloc(1, sizeof(uint64_t));
        char* new_path = device_proxy_rpc_build_path(&path);
        amxc_var_set(cstring_t, rel_path_var, new_path);
        free(new_path);

        request = amxb_async_call(bus_ctx, robj, fname, args, done_fn, call_id);
        if(request == NULL) {
            free(call_id);
            retval = amxd_status_unknown_error;
            goto exit;
        }
        retval = amxd_function_defer(func, call_id, ret, device_proxy_rpc_cancel, request);
        if(retval != amxd_status_ok) {
            free(call_id);
            amxb_close_request(&request);
            goto exit;
        }
        retval = amxd_status_deferred;
    }

exit:
    free(robj);
    amxd_path_clean(&path);
    return retval;
}

static amxd_status_t device_proxy_rpc_local(amxd_object_t* object,
                                            amxd_function_t* func,
                                            amxc_var_t* args,
                                            amxc_var_t* ret) {
    amxd_status_t retval = amxd_status_object_not_found;
    const char* rel_path = GET_CHAR(args, "rel_path");

    if((rel_path == NULL) || (*rel_path == 0)) {
        retval = amxd_function_call_base(func, object, args, ret);
        // TODO: when recursive (get & gsdm) it must be forwarded to all
        //       this can only be done when all proxied objects are known
        //       For the get the depth must be substracted by 1 (this object)
        //       The already filled response must be stored until all
        //       other objects have replied
        goto exit;
    } else {
        amxc_llist_t paths;
        amxc_llist_init(&paths);
        amxd_object_resolve_pathf(object, &paths, "%s", rel_path);
        if(!amxc_llist_is_empty(&paths)) {
            retval = amxd_function_call_base(func, object, args, ret);
            amxc_llist_clean(&paths, amxc_string_list_it_free);
        }
    }

exit:
    return retval;
}

static amxd_status_t device_proxy_rpc_impl(amxd_object_t* object,
                                           amxd_function_t* func,
                                           amxc_var_t* args,
                                           amxc_var_t* ret,
                                           amxb_be_done_cb_fn_t done_fn) {
    amxd_status_t retval = amxd_status_object_not_found;

    retval = device_proxy_rpc_local(object, func, args, ret);
    if(retval != amxd_status_object_not_found) {
        goto exit;
    }

    retval = device_proxy_rpc_forward(func, args, ret, done_fn);

exit:
    return retval;
}

amxd_status_t device_proxy_rpc_transl_path(amxd_object_t* object,
                                           amxd_function_t* func,
                                           amxc_var_t* args,
                                           amxc_var_t* ret) {
    amxd_status_t retval = amxd_status_object_not_found;

    retval = device_proxy_rpc_impl(object, func, args, ret, device_proxy_rpc_done_transl_path);

    return retval;
}

amxd_status_t device_proxy_rpc_transl_data(amxd_object_t* object,
                                           amxd_function_t* func,
                                           amxc_var_t* args,
                                           amxc_var_t* ret) {

    amxd_status_t retval = amxd_status_object_not_found;

    retval = device_proxy_rpc_impl(object, func, args, ret, device_proxy_rpc_done_transl_data);

    return retval;
}

amxd_status_t device_proxy_rpc(amxd_object_t* object,
                               amxd_function_t* func,
                               amxc_var_t* args,
                               amxc_var_t* ret) {

    amxd_status_t retval = amxd_status_object_not_found;

    retval = device_proxy_rpc_impl(object, func, args, ret, device_proxy_rpc_done);

    return retval;
}