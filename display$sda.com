$!
$ if "''p1'" .nes. ""
$	then
$		debug = "/debug"
$		define sda sda_debug
$	else
$		debug = ""
$		if "''f$trnln("SDA")'" .nes. "" then deassign sda
$	endif
$!
$ cc/list display$sda.c+sys$library:sys$lib_c/lib 'debug
$ set command /object /list display_sda.cld
$!
$ link/share /debug -
        display$sda.obj, -
	display_sda.obj, -
        sys$library:vms$volatile_private_interfaces /library, -
        sys$input/option
symbol_vector=(sda$extend=procedure)
symbol_vector=(sda$extend_version=data)
$
$ DEFINE DISPLAY$SDA "''F$PARSE("DISPLAY$SDA.EXE;",F$ENVIRONMENT("PROCEDURE")'"
