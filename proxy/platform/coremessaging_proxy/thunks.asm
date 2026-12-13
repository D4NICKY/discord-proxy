; Jump thunks for CoreMessaging.dll exports: arguments pass through untouched,
; so the signatures do not have to be known. Order must match kNames.
EXTERN dp_cm_ptrs:QWORD

.code

dp_cm_CoreUICallComputeMaximumMessageSize PROC
    jmp QWORD PTR [dp_cm_ptrs + 0]
dp_cm_CoreUICallComputeMaximumMessageSize ENDP

dp_cm_CoreUICallCreateConversationHost PROC
    jmp QWORD PTR [dp_cm_ptrs + 8]
dp_cm_CoreUICallCreateConversationHost ENDP

dp_cm_CoreUICallCreateEndpointHost PROC
    jmp QWORD PTR [dp_cm_ptrs + 16]
dp_cm_CoreUICallCreateEndpointHost ENDP

dp_cm_CoreUICallCreateEndpointHostWithSendPriority PROC
    jmp QWORD PTR [dp_cm_ptrs + 24]
dp_cm_CoreUICallCreateEndpointHostWithSendPriority ENDP

dp_cm_CoreUICallGetAddressOfParameterInBuffer PROC
    jmp QWORD PTR [dp_cm_ptrs + 32]
dp_cm_CoreUICallGetAddressOfParameterInBuffer ENDP

dp_cm_CoreUICallReceive PROC
    jmp QWORD PTR [dp_cm_ptrs + 40]
dp_cm_CoreUICallReceive ENDP

dp_cm_CoreUICallSend PROC
    jmp QWORD PTR [dp_cm_ptrs + 48]
dp_cm_CoreUICallSend ENDP

dp_cm_CoreUICallSendVaList PROC
    jmp QWORD PTR [dp_cm_ptrs + 56]
dp_cm_CoreUICallSendVaList ENDP

dp_cm_CoreUIConfigureTestHost PROC
    jmp QWORD PTR [dp_cm_ptrs + 64]
dp_cm_CoreUIConfigureTestHost ENDP

dp_cm_CoreUIConfigureUserIntegration PROC
    jmp QWORD PTR [dp_cm_ptrs + 72]
dp_cm_CoreUIConfigureUserIntegration ENDP

dp_cm_CoreUICreate PROC
    jmp QWORD PTR [dp_cm_ptrs + 80]
dp_cm_CoreUICreate ENDP

dp_cm_CoreUICreateAnonymousStream PROC
    jmp QWORD PTR [dp_cm_ptrs + 88]
dp_cm_CoreUICreateAnonymousStream ENDP

dp_cm_CoreUICreateEx PROC
    jmp QWORD PTR [dp_cm_ptrs + 96]
dp_cm_CoreUICreateEx ENDP

dp_cm_CoreUIInitializeTestService PROC
    jmp QWORD PTR [dp_cm_ptrs + 104]
dp_cm_CoreUIInitializeTestService ENDP

dp_cm_CoreUIOpenExisting PROC
    jmp QWORD PTR [dp_cm_ptrs + 112]
dp_cm_CoreUIOpenExisting ENDP

dp_cm_CoreUIRouteToTestRegistrar PROC
    jmp QWORD PTR [dp_cm_ptrs + 120]
dp_cm_CoreUIRouteToTestRegistrar ENDP

dp_cm_CoreUIUninitializeTestService PROC
    jmp QWORD PTR [dp_cm_ptrs + 128]
dp_cm_CoreUIUninitializeTestService ENDP

dp_cm_CreateDispatcherQueueController PROC
    jmp QWORD PTR [dp_cm_ptrs + 136]
dp_cm_CreateDispatcherQueueController ENDP

dp_cm_CreateDispatcherQueueForCurrentThread PROC
    jmp QWORD PTR [dp_cm_ptrs + 144]
dp_cm_CreateDispatcherQueueForCurrentThread ENDP

dp_cm_DllCanUnloadNow PROC
    jmp QWORD PTR [dp_cm_ptrs + 152]
dp_cm_DllCanUnloadNow ENDP

dp_cm_DllGetActivationFactory PROC
    jmp QWORD PTR [dp_cm_ptrs + 160]
dp_cm_DllGetActivationFactory ENDP

dp_cm_DllGetClassObject PROC
    jmp QWORD PTR [dp_cm_ptrs + 168]
dp_cm_DllGetClassObject ENDP

dp_cm_GetDispatcherQueueForCurrentThread PROC
    jmp QWORD PTR [dp_cm_ptrs + 176]
dp_cm_GetDispatcherQueueForCurrentThread ENDP

dp_cm_MsgBlobCreateShared PROC
    jmp QWORD PTR [dp_cm_ptrs + 184]
dp_cm_MsgBlobCreateShared ENDP

dp_cm_MsgBlobCreateStack PROC
    jmp QWORD PTR [dp_cm_ptrs + 192]
dp_cm_MsgBlobCreateStack ENDP

dp_cm_MsgBufferShare PROC
    jmp QWORD PTR [dp_cm_ptrs + 200]
dp_cm_MsgBufferShare ENDP

dp_cm_MsgRelease PROC
    jmp QWORD PTR [dp_cm_ptrs + 208]
dp_cm_MsgRelease ENDP

dp_cm_MsgStringCreateShared PROC
    jmp QWORD PTR [dp_cm_ptrs + 216]
dp_cm_MsgStringCreateShared ENDP

dp_cm_MsgStringCreateStack PROC
    jmp QWORD PTR [dp_cm_ptrs + 224]
dp_cm_MsgStringCreateStack ENDP

dp_cm_ServiceMain PROC
    jmp QWORD PTR [dp_cm_ptrs + 232]
dp_cm_ServiceMain ENDP

dp_cm_SvchostPushServiceGlobals PROC
    jmp QWORD PTR [dp_cm_ptrs + 240]
dp_cm_SvchostPushServiceGlobals ENDP

END
