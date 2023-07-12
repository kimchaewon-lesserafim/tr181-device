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

#include "device_diagnostics.h"
#include "mod_debug_info.h"

// module trace zone
#define ME "mod-debug"

static bool file_exist(const char* filename) {
    struct stat file_stat;
    bool exist = false;
    memset(&file_stat, 0, sizeof(struct stat));

    when_str_empty(filename, exit);
    exist = (stat(filename, &file_stat) != -1);

exit:
    return exist;
}

/**
   @brief
   Read the information from the file descriptor and save to a string.

   @param[in] fd file descriptor.
   @param[out] string string containing the information of the fd appended.
 */
static void read_from_fd(const int fd, amxc_string_t* string) {
    SAH_TRACEZ_IN(ME);
    char buffer[STDOUT_BUFFER_SIZE];
    ssize_t bytes = 0;

    when_null_trace(string, exit, ERROR, "Output string is not initialised.");
    when_false_trace(fd > 0, exit, ERROR, "File descriptor is not bigger than 0.");

    bytes = read(fd, buffer, STDOUT_BUFFER_SIZE);
    when_true_trace(((bytes <= 0) || (bytes >= STDOUT_BUFFER_SIZE)), exit, ERROR, "Problem with the buffer size");

    if(buffer[0] != '\0') {
        buffer[bytes] = 0;
        amxc_string_append(string, buffer, bytes);
    }

exit:
    SAH_TRACEZ_OUT(ME);
}

void debug_delete_test_script(void) {
    amxc_string_t script_file;

    amxc_string_init(&script_file, 0);
    amxc_string_setf(&script_file, "%s.sh", GETDEBUG_SCRIPT_FILE);

    when_str_empty(amxc_string_get(&script_file, 0), exit);

    if(access(amxc_string_get(&script_file, 0), F_OK) == 0) {
        remove(amxc_string_get(&script_file, 0));
    }

exit:
    amxc_string_clean(&script_file);
}

/**
 * @brief
 * Check the status of the getDebugInformation
 *
 * @param function_name
 * @param params
 * @param ret
 * @return int
 */
int mod_debug_info_check(UNUSED const char* function_name,
                         amxc_var_t* params,
                         amxc_var_t* ret) {
    amxp_subproc_t* proc_getdebug = NULL;
    amxc_string_t string_stdout;
    debug_info_status status = error_other;
    const int32_t pid = GET_INT32(params, DEBUG_RET_KEY_PROC_PID);
    const int32_t fd_stdout = GET_INT32(params, DEBUG_RET_KEY_PROC_FD_STDOUT);
    const char* file_path = GET_CHAR(params, DEBUG_INFO_KEY_FILEPATH);
    const char* debug_status_str = NULL;
    int ret_value = -1;

    amxc_string_init(&string_stdout, 0);

    debug_status_str = DEBUG_INFO_STATUS_ERROR_OTHER;
    status = error_other;

    when_true_trace(fd_stdout == 0, exit, ERROR, "No file descriptor found");
    when_true_trace(pid == 0, exit, ERROR, "Process id not found");

    proc_getdebug = amxp_subproc_find(pid);
    when_null_trace(proc_getdebug, exit, ERROR, "No sub process found");

    ret_value = amxp_subproc_wait(proc_getdebug, 1);

    if(ret_value == 1) {
        read_from_fd(fd_stdout, &string_stdout);
        SAH_TRACE_INFO("%s", string_stdout.buffer);
        status = not_complete;
        debug_status_str = DEBUG_INFO_STATUS_NOT_COMPLETE;
    } else if(ret_value == -1) {
        debug_status_str = DEBUG_INFO_STATUS_ERROR_INT;
        status = error_internal;
        debug_delete_test_script();
    } else if(ret_value == 0) {
        if((file_path != NULL) && (file_exist(file_path))) {
            debug_status_str = DEBUG_INFO_STATUS_COMPLETE;
            status = complete;
        } else {
            debug_status_str = DEBUG_INFO_STATUS_ERROR_INT;
            status = error_internal;
        }
        debug_delete_test_script();
    }

exit:
    amxc_var_add_key(cstring_t, ret, DEBUG_INFO_RESULTS_KEY, file_path);
    amxc_var_add_key(cstring_t, ret, DEBUG_INFO_STATUS_KEY, debug_status_str);
    amxc_string_clean(&string_stdout);
    return status;
}