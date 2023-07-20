/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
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
#include <sys/stat.h>

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "device.h"
#include "device_diagnostics.h"

/**
 * @brief
 * start function for getDebugInformation Tool
 *
 * @param check_function Callback function to be called when getDebugInformation finishes
 * @param sch Scheduler (Kill previous test before launching another one)
 * @param ret output arguments
 * @return amxd_status_t
 */
amxd_status_t debug_info_start(void (* check_function)(const char* const,
                                                       const amxc_var_t* const,
                                                       void* const),
                               debug_info_scheduler_t* sch,
                               amxc_var_t* ret) {
    amxd_status_t ret_status = amxd_status_unknown_error;
    int ret_val = -1;
    amxc_var_t mod_args;
    amxc_var_t mod_ret;
    amxp_subproc_t* proc = NULL;

    amxc_var_init(&mod_args);
    amxc_var_init(&mod_ret);
    amxc_var_set_type(&mod_args, AMXC_VAR_ID_HTABLE);
    amxc_var_set_type(&mod_ret, AMXC_VAR_ID_HTABLE);

    when_null_trace(ret, exit, ERROR, "Invalid argument");
    amxc_var_add_key(cstring_t, ret, DEBUG_INFO_RESULTS_KEY, NULL);
    amxc_var_add_key(cstring_t, ret, DEBUG_INFO_STATUS_KEY, DEBUG_INFO_STATUS_ERROR_OTHER);

    when_null_trace(check_function, exit, ERROR, "There is no check function");
    when_null_trace(sch, exit, ERROR, "Scheduler has not been initialized");

    if(sch->pid > 0) {
        debug_info_stop(sch);
    }

    amxc_var_add_key(cstring_t, &mod_args, DEBUG_INFO_KEY_ALL, DEBUG_FILEPATH);
    ret_val = amxm_execute_function(MOD_DEBUG_INFO_NAME, MOD_DEBUG_INFO_CTRL, "start-debug", &mod_args, &mod_ret);
    when_failed_trace(ret_val, exit, ERROR, "Failed to execute the start-debug function.");

    sch->pid = GET_INT32(&mod_ret, DEBUG_RET_KEY_PROC_PID);
    when_true_trace(sch->pid <= 0, exit, ERROR, "No process id after executing the start-debug function");

    proc = amxp_subproc_find(sch->pid);
    when_null_trace(proc, exit, ERROR, "No sub process found after executing the start-debug function");

    ret_val = amxp_slot_connect(proc->sigmngr, "stop", NULL, check_function, sch);
    when_true_trace(ret_val != 0, exit, ERROR, "Failed to register slot for stop signal");

    ret_status = amxd_status_deferred;
exit:
    amxc_var_clean(&mod_args);
    amxc_var_clean(&mod_ret);
    return ret_status;
}

/**
 * @brief
 * Function that verify if the current test has finished successfully or not (callback function).
 * Provides the final status of the deferred function.
 *
 * @param event_name
 * @param data Event data, contains exit code from the getDebugInformation process
 * @param priv Private data, contains the scheduler
 */
void debug_info_sched_check(UNUSED const char* const event_name,
                            const amxc_var_t* const data,
                            void* const priv) {
    amxc_var_t* mod_ret = NULL;
    amxc_var_t* mod_args = NULL;
    debug_info_status status = not_complete;
    debug_info_scheduler_t* sch = (debug_info_scheduler_t*) priv;

    amxc_var_new(&mod_ret);
    amxc_var_new(&mod_args);
    amxc_var_set_type(mod_ret, AMXC_VAR_ID_HTABLE);
    amxc_var_set_type(mod_args, AMXC_VAR_ID_HTABLE);

    when_null(data, exit);
    when_null(GET_ARG(data, DEBUG_RET_KEY_EXIT_CODE), exit);
    when_null(sch, exit);
    amxc_var_add_key(uint32_t, mod_args, DEBUG_RET_KEY_EXIT_CODE, GET_UINT32(data, DEBUG_RET_KEY_EXIT_CODE));
    amxc_var_add_key(cstring_t, mod_args, DEBUG_INFO_KEY_FILEPATH, DEBUG_FILEPATH);

    status = amxm_execute_function(MOD_DEBUG_INFO_NAME, MOD_DEBUG_INFO_CTRL, "check-debug", mod_args, mod_ret);

    if(status == complete) {
        amxd_function_deferred_done(sch->call_id, amxd_status_ok, mod_ret, NULL);
    } else if((status == error_other) || (status == error_internal)) {
        amxd_function_deferred_done(sch->call_id, amxd_status_unknown_error, mod_ret, NULL);
    }

    // Subprocess terminated with child
    sch->pid = 0;

exit:
    amxc_var_delete(&mod_args);
    amxc_var_delete(&mod_ret);
}

/**
 * @brief
 * Stop function for getDebugInformation tool
 *
 * @param sched Scheduler (Kill previous test before launching another one)
 * @return amxd_status_t
 */
amxd_status_t debug_info_stop(debug_info_scheduler_t* sch) {
    amxc_var_t* mod_ret = NULL;
    amxc_var_t* mod_args = NULL;
    int32_t rv = -1;

    amxc_var_new(&mod_args);
    amxc_var_new(&mod_ret);
    amxc_var_set_type(mod_args, AMXC_VAR_ID_HTABLE);
    amxc_var_set_type(mod_ret, AMXC_VAR_ID_HTABLE);

    when_null_trace(sch, exit, ERROR, "Invalid argument");

    amxc_var_add_key(int32_t, mod_args, DEBUG_RET_KEY_PROC_PID, sch->pid);

    rv = amxm_execute_function(MOD_DEBUG_INFO_NAME, MOD_DEBUG_INFO_CTRL, "stop-debug", mod_args, mod_ret);

    sch->pid = 0;

exit:
    amxd_function_deferred_done(sch->call_id, amxd_status_ok, mod_ret, NULL);
    amxc_var_delete(&mod_args);
    amxc_var_delete(&mod_ret);
    return rv;
}
