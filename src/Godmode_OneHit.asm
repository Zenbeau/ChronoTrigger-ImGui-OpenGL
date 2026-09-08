.686p
.model flat, C

.code
ALIGN 8

EXTERN godmode_flag : BYTE
EXTERN ohk_flag : BYTE
EXTERN JumpBack0 : DWORD

Godmode_OHK PROC
newmemA:
    push edx
    mov edx, [eax+ecx+15h]
    cmp edx , 98h // isPlayer check
    pop edx
    je godmode
    cmp byte ptr [ohk_flag], 1
    je ohk
    jmp codeA

godmode: 
    cmp byte ptr [godmode_flag], 0
    je codeA

    mov bx, 999
    mov[eax + ecx], bx
    lea ecx, [edi + 04]
    jmp[JumpBack0]

ohk:
    mov byte ptr [eax + ecx], 0
    lea ecx, [edi + 04]
    jmp[JumpBack0]

codeA:
    mov[eax + ecx], bl
    lea ecx, [edi + 04]
    jmp[JumpBack0]
    
Godmode_OHK ENDP 
END