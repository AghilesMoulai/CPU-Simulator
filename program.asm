.DATA
; Déclarations de variables pour DS
x       DW 10
y       DW 5
arr     DB 1,2,3,4    
val     DB 99

.CODE
start:
; --- 1. Adressages de base ---
    MOV AX, 3
    MOV BX, AX
    MOV CX, y
    MOV DX, [BX]        
equal_label:
    CMP AX, BX
    ADD BX, AX
    JZ equal_label
    JS n_equal_label
    MOV AX, 9999999
n_equal_label:
    CMP AX, BX 
    ADD AX, 10          
    PUSH AX
    PUSH
    POP CX
    POP
    MOV AX, 3
    MOV BX, 0
    ALLOC
    MOV CX, 2
    MOV [ES:CX], BX
    MOV CX, [ES:CX]
    FREE
    MOV AX, 4
    MOV BX, 1
    ALLOC
    FREE
    MOV AX, 2
    MOV BX, 2
    ALLOC
    FREE
    HALT
