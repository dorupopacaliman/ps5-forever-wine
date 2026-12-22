/*
 * PS5 syscall entry points for ntdll functions with 8-bit or 16-bit arguments
 *
 * A PE caller only writes the low 8 or 16 bits of such an argument: the rest of
 * the register or stack slot is undefined in the Windows ABI, and the syscall
 * dispatcher forwards the whole slot. Clang's SysV code instead relies on the
 * caller having extended the value to 32 bits, so stale upper bits could turn
 * FALSE into TRUE. Take the full slot here and truncate it explicitly.
 *
 * Include this right before the syscall table. Every syscall with an argument
 * narrower than 32 bits needs an entry.
 */

#ifndef __WINE_NTDLL_PS5_SYSCALL_ARGS_H
#define __WINE_NTDLL_PS5_SYSCALL_ARGS_H

static NTSTATUS WINAPI ps5_syscall_NtSetDebugFilterState( ULONG component_id, ULONG level,
                                                          ULONG_PTR state )
{
    return NtSetDebugFilterState( component_id, level, (BOOLEAN)state );
}

static NTSTATUS WINAPI ps5_syscall_NtQueryDefaultLocale( ULONG_PTR user, LCID *lcid )
{
    return NtQueryDefaultLocale( (BOOLEAN)user, lcid );
}

static NTSTATUS WINAPI ps5_syscall_NtSetDefaultLocale( ULONG_PTR user, LCID lcid )
{
    return NtSetDefaultLocale( (BOOLEAN)user, lcid );
}

static NTSTATUS WINAPI ps5_syscall_NtSetDefaultUILanguage( ULONG_PTR lang )
{
    return NtSetDefaultUILanguage( (LANGID)lang );
}

static NTSTATUS WINAPI ps5_syscall_NtLockFile( HANDLE file, HANDLE event, PIO_APC_ROUTINE apc,
                                               void *apc_user, IO_STATUS_BLOCK *io_status,
                                               LARGE_INTEGER *offset, LARGE_INTEGER *count,
                                               ULONG *key, ULONG_PTR dont_wait,
                                               ULONG_PTR exclusive )
{
    return NtLockFile( file, event, apc, apc_user, io_status, offset, count, key, (BOOLEAN)dont_wait, (BOOLEAN)exclusive );
}

static NTSTATUS WINAPI ps5_syscall_NtQueryDirectoryFile( HANDLE handle, HANDLE event,
                                                         PIO_APC_ROUTINE apc_routine,
                                                         void *apc_context, IO_STATUS_BLOCK *io,
                                                         void *buffer, ULONG length,
                                                         FILE_INFORMATION_CLASS info_class,
                                                         ULONG_PTR single_entry,
                                                         UNICODE_STRING *mask,
                                                         ULONG_PTR restart_scan )
{
    return NtQueryDirectoryFile( handle, event, apc_routine, apc_context, io, buffer, length, info_class, (BOOLEAN)single_entry, mask, (BOOLEAN)restart_scan );
}

static NTSTATUS WINAPI ps5_syscall_NtNotifyChangeDirectoryFile( HANDLE handle, HANDLE event,
                                                                PIO_APC_ROUTINE apc,
                                                                void *apc_context,
                                                                IO_STATUS_BLOCK *iosb,
                                                                void *buffer, ULONG buffer_size,
                                                                ULONG filter, ULONG_PTR subtree )
{
    return NtNotifyChangeDirectoryFile( handle, event, apc, apc_context, iosb, buffer, buffer_size, filter, (BOOLEAN)subtree );
}

static NTSTATUS WINAPI ps5_syscall_NtQueryEaFile( HANDLE handle, IO_STATUS_BLOCK *io, void *buffer,
                                                  ULONG length, ULONG_PTR single_entry, void *list,
                                                  ULONG list_len, ULONG *index, ULONG_PTR restart )
{
    return NtQueryEaFile( handle, io, buffer, length, (BOOLEAN)single_entry, list, list_len, index, (BOOLEAN)restart );
}

static NTSTATUS WINAPI ps5_syscall_NtNotifyChangeMultipleKeys( HANDLE key, ULONG count,
                                                               OBJECT_ATTRIBUTES *attr,
                                                               HANDLE event, PIO_APC_ROUTINE apc,
                                                               void *apc_context,
                                                               IO_STATUS_BLOCK *io, ULONG filter,
                                                               ULONG_PTR subtree, void *buffer,
                                                               ULONG length, ULONG_PTR async )
{
    return NtNotifyChangeMultipleKeys( key, count, attr, event, apc, apc_context, io, filter, (BOOLEAN)subtree, buffer, length, (BOOLEAN)async );
}

static NTSTATUS WINAPI ps5_syscall_NtNotifyChangeKey( HANDLE key, HANDLE event,
                                                      PIO_APC_ROUTINE apc, void *apc_context,
                                                      IO_STATUS_BLOCK *io, ULONG filter,
                                                      ULONG_PTR subtree, void *buffer,
                                                      ULONG length, ULONG_PTR async )
{
    return NtNotifyChangeKey( key, event, apc, apc_context, io, filter, (BOOLEAN)subtree, buffer, length, (BOOLEAN)async );
}

static NTSTATUS WINAPI ps5_syscall_NtOpenThreadTokenEx( HANDLE thread, DWORD access,
                                                        ULONG_PTR self, DWORD attributes,
                                                        HANDLE *handle )
{
    return NtOpenThreadTokenEx( thread, access, (BOOLEAN)self, attributes, handle );
}

static NTSTATUS WINAPI ps5_syscall_NtOpenThreadToken( HANDLE thread, DWORD access, ULONG_PTR self,
                                                      HANDLE *handle )
{
    return NtOpenThreadToken( thread, access, (BOOLEAN)self, handle );
}

static NTSTATUS WINAPI ps5_syscall_NtDuplicateToken( HANDLE token, ACCESS_MASK access,
                                                     OBJECT_ATTRIBUTES *attr,
                                                     ULONG_PTR effective_only, TOKEN_TYPE type,
                                                     HANDLE *handle )
{
    return NtDuplicateToken( token, access, attr, (BOOLEAN)effective_only, type, handle );
}

static NTSTATUS WINAPI ps5_syscall_NtAdjustGroupsToken( HANDLE token, ULONG_PTR reset,
                                                        TOKEN_GROUPS *groups, ULONG length,
                                                        TOKEN_GROUPS *prev, ULONG *retlen )
{
    return NtAdjustGroupsToken( token, (BOOLEAN)reset, groups, length, prev, retlen );
}

static NTSTATUS WINAPI ps5_syscall_NtAdjustPrivilegesToken( HANDLE token, ULONG_PTR disable,
                                                            TOKEN_PRIVILEGES *privs, DWORD length,
                                                            TOKEN_PRIVILEGES *prev, DWORD *retlen )
{
    return NtAdjustPrivilegesToken( token, (BOOLEAN)disable, privs, length, prev, retlen );
}

static NTSTATUS WINAPI ps5_syscall_NtAccessCheckAndAuditAlarm( UNICODE_STRING *subsystem,
                                                               HANDLE handle,
                                                               UNICODE_STRING *typename,
                                                               UNICODE_STRING *objectname,
                                                               PSECURITY_DESCRIPTOR descr,
                                                               ACCESS_MASK access,
                                                               GENERIC_MAPPING *mapping,
                                                               ULONG_PTR creation,
                                                               ACCESS_MASK *access_granted,
                                                               NTSTATUS *access_status,
                                                               BOOLEAN *onclose )
{
    return NtAccessCheckAndAuditAlarm( subsystem, handle, typename, objectname, descr, access, mapping, (BOOLEAN)creation, access_granted, access_status, onclose );
}

static NTSTATUS WINAPI ps5_syscall_NtAccessCheckByTypeAndAuditAlarm( UNICODE_STRING *subsystem,
                                                                     HANDLE handle,
                                                                     UNICODE_STRING *typename,
                                                                     UNICODE_STRING *objectname,
                                                                     PSECURITY_DESCRIPTOR descr,
                                                                     PSID sid, ACCESS_MASK access,
                                                                     AUDIT_EVENT_TYPE audit_type,
                                                                     ULONG flags,
                                                                     OBJECT_TYPE_LIST *obj_list,
                                                                     ULONG list_len,
                                                                     GENERIC_MAPPING *mapping,
                                                                     ULONG_PTR creation,
                                                                     ACCESS_MASK *access_granted,
                                                                     NTSTATUS *access_status,
                                                                     BOOLEAN *onclose )
{
    return NtAccessCheckByTypeAndAuditAlarm( subsystem, handle, typename, objectname, descr, sid, access, audit_type, flags, obj_list, list_len, mapping, (BOOLEAN)creation, access_granted, access_status, onclose );
}

static NTSTATUS WINAPI ps5_syscall_NtCloseObjectAuditAlarm( UNICODE_STRING *subsystem,
                                                            HANDLE handle, ULONG_PTR onclose )
{
    return NtCloseObjectAuditAlarm( subsystem, handle, (BOOLEAN)onclose );
}

static NTSTATUS WINAPI ps5_syscall_NtContinue( CONTEXT *context, ULONG_PTR alertable )
{
    return NtContinue( context, (BOOLEAN)alertable );
}

static NTSTATUS WINAPI ps5_syscall_NtSetTimerResolution( ULONG res, ULONG_PTR set,
                                                         ULONG *current_res )
{
    return NtSetTimerResolution( res, (BOOLEAN)set, current_res );
}

static NTSTATUS WINAPI ps5_syscall_NtCreateEvent( HANDLE *handle, ACCESS_MASK access,
                                                  const OBJECT_ATTRIBUTES *attr, EVENT_TYPE type,
                                                  ULONG_PTR state )
{
    return NtCreateEvent( handle, access, attr, type, (BOOLEAN)state );
}

static NTSTATUS WINAPI ps5_syscall_NtCreateMutant( HANDLE *handle, ACCESS_MASK access,
                                                   const OBJECT_ATTRIBUTES *attr, ULONG_PTR owned )
{
    return NtCreateMutant( handle, access, attr, (BOOLEAN)owned );
}

static NTSTATUS WINAPI ps5_syscall_NtWaitForDebugEvent( HANDLE handle, ULONG_PTR alertable,
                                                        LARGE_INTEGER *timeout,
                                                        DBGUI_WAIT_STATE_CHANGE *state )
{
    return NtWaitForDebugEvent( handle, (BOOLEAN)alertable, timeout, state );
}

static NTSTATUS WINAPI ps5_syscall_NtWaitForSingleObject( HANDLE handle, ULONG_PTR alertable,
                                                          const LARGE_INTEGER *timeout )
{
    return NtWaitForSingleObject( handle, (BOOLEAN)alertable, timeout );
}

static NTSTATUS WINAPI ps5_syscall_NtQueryDirectoryObject( HANDLE handle,
                                                           DIRECTORY_BASIC_INFORMATION *buffer,
                                                           ULONG size, ULONG_PTR single_entry,
                                                           ULONG_PTR restart, ULONG *context,
                                                           ULONG *ret_size )
{
    return NtQueryDirectoryObject( handle, buffer, size, (BOOLEAN)single_entry, (BOOLEAN)restart, context, ret_size );
}

static NTSTATUS WINAPI ps5_syscall_NtSetTimer( HANDLE handle, const LARGE_INTEGER *when,
                                               PTIMER_APC_ROUTINE callback, void *arg,
                                               ULONG_PTR resume, ULONG period, BOOLEAN *state )
{
    return NtSetTimer( handle, when, callback, arg, (BOOLEAN)resume, period, state );
}

static NTSTATUS WINAPI ps5_syscall_NtWaitForMultipleObjects( DWORD count, const HANDLE *handles,
                                                             WAIT_TYPE type, ULONG_PTR alertable,
                                                             const LARGE_INTEGER *timeout )
{
    return NtWaitForMultipleObjects( count, handles, type, (BOOLEAN)alertable, timeout );
}

static NTSTATUS WINAPI ps5_syscall_NtSignalAndWaitForSingleObject( HANDLE signal, HANDLE wait,
                                                                   ULONG_PTR alertable,
                                                                   const LARGE_INTEGER *timeout )
{
    return NtSignalAndWaitForSingleObject( signal, wait, (BOOLEAN)alertable, timeout );
}

static NTSTATUS WINAPI ps5_syscall_NtWaitForKeyedEvent( HANDLE handle, const void *key,
                                                        ULONG_PTR alertable,
                                                        const LARGE_INTEGER *timeout )
{
    return NtWaitForKeyedEvent( handle, key, (BOOLEAN)alertable, timeout );
}

static NTSTATUS WINAPI ps5_syscall_NtReleaseKeyedEvent( HANDLE handle, const void *key,
                                                        ULONG_PTR alertable,
                                                        const LARGE_INTEGER *timeout )
{
    return NtReleaseKeyedEvent( handle, key, (BOOLEAN)alertable, timeout );
}

static NTSTATUS WINAPI ps5_syscall_NtDelayExecution( ULONG_PTR alertable,
                                                     const LARGE_INTEGER *timeout )
{
    return NtDelayExecution( (BOOLEAN)alertable, timeout );
}

static NTSTATUS WINAPI ps5_syscall_NtRemoveIoCompletionEx( HANDLE handle,
                                                           FILE_IO_COMPLETION_INFORMATION *info,
                                                           ULONG count, ULONG *written,
                                                           LARGE_INTEGER *timeout,
                                                           ULONG_PTR alertable )
{
    return NtRemoveIoCompletionEx( handle, info, count, written, timeout, (BOOLEAN)alertable );
}

static NTSTATUS WINAPI ps5_syscall_NtAcceptConnectPort( HANDLE *handle, ULONG id, LPC_MESSAGE *msg,
                                                        ULONG_PTR accept, LPC_SECTION_WRITE *write,
                                                        LPC_SECTION_READ *read )
{
    return NtAcceptConnectPort( handle, id, msg, (BOOLEAN)accept, write, read );
}

static NTSTATUS WINAPI ps5_syscall_NtDeleteAtom( ULONG_PTR atom )
{
    return NtDeleteAtom( (RTL_ATOM)atom );
}

static NTSTATUS WINAPI ps5_syscall_NtQueryInformationAtom( ULONG_PTR atom,
                                                           ATOM_INFORMATION_CLASS class, void *ptr,
                                                           ULONG size, ULONG *retsize )
{
    return NtQueryInformationAtom( (RTL_ATOM)atom, class, ptr, size, retsize );
}

static NTSTATUS WINAPI ps5_syscall_NtCommitTransaction( HANDLE transaction, ULONG_PTR wait )
{
    return NtCommitTransaction( transaction, (BOOLEAN)wait );
}

static NTSTATUS WINAPI ps5_syscall_NtRollbackTransaction( HANDLE transaction, ULONG_PTR wait )
{
    return NtRollbackTransaction( transaction, (BOOLEAN)wait );
}

static NTSTATUS WINAPI ps5_syscall_NtInitiatePowerAction( POWER_ACTION action,
                                                          SYSTEM_POWER_STATE state, ULONG flags,
                                                          ULONG_PTR async )
{
    return NtInitiatePowerAction( action, state, flags, (BOOLEAN)async );
}

static NTSTATUS WINAPI ps5_syscall_NtCreateThread( HANDLE *handle, ACCESS_MASK access,
                                                   OBJECT_ATTRIBUTES *attr, HANDLE process,
                                                   CLIENT_ID *id, CONTEXT *ctx, INITIAL_TEB *teb,
                                                   ULONG_PTR suspended )
{
    return NtCreateThread( handle, access, attr, process, id, ctx, teb, (BOOLEAN)suspended );
}

/* redirect the table entries; direct calls through the wrappers are equivalent */
#define NtSetDebugFilterState ps5_syscall_NtSetDebugFilterState
#define NtQueryDefaultLocale ps5_syscall_NtQueryDefaultLocale
#define NtSetDefaultLocale ps5_syscall_NtSetDefaultLocale
#define NtSetDefaultUILanguage ps5_syscall_NtSetDefaultUILanguage
#define NtLockFile ps5_syscall_NtLockFile
#define NtQueryDirectoryFile ps5_syscall_NtQueryDirectoryFile
#define NtNotifyChangeDirectoryFile ps5_syscall_NtNotifyChangeDirectoryFile
#define NtQueryEaFile ps5_syscall_NtQueryEaFile
#define NtNotifyChangeMultipleKeys ps5_syscall_NtNotifyChangeMultipleKeys
#define NtNotifyChangeKey ps5_syscall_NtNotifyChangeKey
#define NtOpenThreadTokenEx ps5_syscall_NtOpenThreadTokenEx
#define NtOpenThreadToken ps5_syscall_NtOpenThreadToken
#define NtDuplicateToken ps5_syscall_NtDuplicateToken
#define NtAdjustGroupsToken ps5_syscall_NtAdjustGroupsToken
#define NtAdjustPrivilegesToken ps5_syscall_NtAdjustPrivilegesToken
#define NtAccessCheckAndAuditAlarm ps5_syscall_NtAccessCheckAndAuditAlarm
#define NtAccessCheckByTypeAndAuditAlarm ps5_syscall_NtAccessCheckByTypeAndAuditAlarm
#define NtCloseObjectAuditAlarm ps5_syscall_NtCloseObjectAuditAlarm
#define NtContinue ps5_syscall_NtContinue
#define NtSetTimerResolution ps5_syscall_NtSetTimerResolution
#define NtCreateEvent ps5_syscall_NtCreateEvent
#define NtCreateMutant ps5_syscall_NtCreateMutant
#define NtWaitForDebugEvent ps5_syscall_NtWaitForDebugEvent
#define NtWaitForSingleObject ps5_syscall_NtWaitForSingleObject
#define NtQueryDirectoryObject ps5_syscall_NtQueryDirectoryObject
#define NtSetTimer ps5_syscall_NtSetTimer
#define NtWaitForMultipleObjects ps5_syscall_NtWaitForMultipleObjects
#define NtSignalAndWaitForSingleObject ps5_syscall_NtSignalAndWaitForSingleObject
#define NtWaitForKeyedEvent ps5_syscall_NtWaitForKeyedEvent
#define NtReleaseKeyedEvent ps5_syscall_NtReleaseKeyedEvent
#define NtDelayExecution ps5_syscall_NtDelayExecution
#define NtRemoveIoCompletionEx ps5_syscall_NtRemoveIoCompletionEx
#define NtAcceptConnectPort ps5_syscall_NtAcceptConnectPort
#define NtDeleteAtom ps5_syscall_NtDeleteAtom
#define NtQueryInformationAtom ps5_syscall_NtQueryInformationAtom
#define NtCommitTransaction ps5_syscall_NtCommitTransaction
#define NtRollbackTransaction ps5_syscall_NtRollbackTransaction
#define NtInitiatePowerAction ps5_syscall_NtInitiatePowerAction
#define NtCreateThread ps5_syscall_NtCreateThread

#endif  /* __WINE_NTDLL_PS5_SYSCALL_ARGS_H */
