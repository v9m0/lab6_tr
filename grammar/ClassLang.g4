grammar ClassLang;

program
    : classDecl EOF
    ;

classDecl
    : CLASS ID LBRACE members RBRACE
    ;

members
    : member members # memberList
    |                # emptyMembers
    ;

member
    : mod typeRef ID SEMI
    ;

mod
    : PRIVATE   # privateMod
    | PUBLIC    # publicMod
    | PROTECTED # protectedMod
    |           # defaultMod
    ;

typeRef
    : INT
    | FLOAT
    | STR
    | ID
    ;

CLASS     : 'class';
PUBLIC    : 'public';
PRIVATE   : 'private';
PROTECTED : 'protected';
INT       : 'int';
FLOAT     : 'float';
STR       : 'str';
LBRACE    : '{';
RBRACE    : '}';
SEMI      : ';';
ID        : [A-Za-z_][A-Za-z0-9_]*;

COMMENT : '//' ~[\r\n]* -> channel(HIDDEN) ;
WS      : [ \t\r\n]+ -> skip ;
