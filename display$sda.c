//////////////////////////////////////////////
//
// DISPLAY$SDA.C
//
//	Peter Weaver	27-OCT-2025	Copied MBX$SDA.C and removed a lot of code
//
// A simple program that takes whatever is passed to it and displays it on the screen.
// This is useful in SDA.INIT files to tell the user what is being done.
//
// For example, SDA.INIT might look like this;
// display message /reverse "Now processing SYS$LOGIN:SDA.INIT"
// display information		! Show the nodename, boottime and current time
// display gmt			! Show the GMT time, TDF offset and Auto Daylight setting
// display message /bold "Look at EXE$GQ_BOOTTIME - Last Boot Time"	! Display the text
// display message/heading "Crash dump from customer"		! Set the heading to the text
// examine EXE$GQ_BOOTTIME
// display message
// display message /bold "EXE$GQ_SYSTIME - Current System Time" /date=symbol=EXE$GQ_SYSTIME
// display message /bold "EXE$GQ_UTC - UTC Time" /date=symbol=EXE$GQ_UTC
// display message
// display message "EXE$GQ_TODCBASE - Time the clock was last adjusted" /bold /date=symbol=EXE$GQ_TODCBASE
// display message "EXE$GQ_SAVED_HWCLOCK - Time of last time adjustment" /bold /date=symbol=EXE$GQ_SAVED_HWCLOCK
// display message
// display message /bold "EXE$GL_TIMEADJUST - Time Adjust - Drifting Time"
// examine EXE$GL_TIMEADJUST
// display message /bold "exe$gl_ticklength - Tick Length for Drifting Time"
// examine exe$gl_ticklength
// display message /reverse SDA.INIT COMPLETE
//
// Build with these commands;
// $!
// $ cc display$sda+sys$library:sys$lib_c/lib
// $ $ set command /object /list display_sda.cld
// $!
// $ link/share -
// 	display$sda.obj, -
//      display_sda, -
// 	sys$library:vms$volatile_private_interfaces /library, -
// 	sys$input/option
// symbol_vector=(sda$extend=procedure)
// symbol_vector=(sda$extend_version=data)
// $
// $ define display$sda sys$disk:[]display$sda ! or, copy display$sda.exe sys$library:
//
//
//////////////////////////////////////////////
// Imported definitions

#define __NEW_STARLET 1
#include <descrip.h>
#include <sda_routines.h>
#include <sda_flagsdef.h>
#include <gen64def.h>
#include <stdio.h>
#include <string.h>
// #include vms_macros
#include stsdef
#include <lib$routines.h>
#include <clidef.h>

#include cli$routines
#include climsgdef
#include <strdef.h>

// #define DEBUG 1

// Global variables

int	sda$extend_version = SDA_FLAGS$K_VERSION;
static char heading_buffer[512] = "not set";


extern  int     *display_cmd;

///////////////////////////////////////////////////////////////////////////////
//
//	This is the main entry point in SDA extension routine called from
//	within SDA.
//
//	sda$extend	transfer_table, cmd_line, sda_flags
//
//	transfer_table	- pointer to the routine transfer table
//	cmd_line	- address of descriptor of the command line passed
//	sda_flags	- flags
//
void sda$extend (int *transfer_table,
		 struct dsc$descriptor_s *cmd_line,
		 SDA_FLAGS sda_flags)
{

	int 		status;

//
// Initialize the table and establish the condition handler
//
	sda$vector_table = transfer_table;
	lib$establish ( sda$cond_handler );


//
// Parse the command that was given, and dispatch the routine defined in the .CLD
//
	status = cli$dcl_parse ( cmd_line, &display_cmd );
	if ( !$VMS_STATUS_SUCCESS (status) )  return;
	status = cli$dispatch ();
	if ( !$VMS_STATUS_SUCCESS (status) )  {
		return;
	}

	return;

}

// **************************************************************
void	display_message()
{
	int i;
	int status;
	char date_text[512];
	static GENERIC_64 date_64;
	static int date_len;
//	static int      buflen;

	static char esc_buff[2];
	struct dsc$descriptor_s esc_d = { sizeof(esc_buff), DSC$K_DTYPE_T,DSC$K_CLASS_S,esc_buff};

	esc_buff[0] = '\033';
	esc_buff[1] = '[';
//	esc_buff[2] = '\0';
	esc_d.dsc$w_length = 2;

	$DESCRIPTOR (parm_1, "P1");
	$DESCRIPTOR (heading, "HEADING");
	$DESCRIPTOR (bold, "BOLD");
	$DESCRIPTOR (reverse, "REVERSE");
	$DESCRIPTOR (date_cli, "DATE");
	$DESCRIPTOR (date_symbol, "DATE.SYMBOL");
	$DESCRIPTOR (string_cli, "STRING");
	$DESCRIPTOR (string_symbol, "STRING.SYMBOL");
	$DESCRIPTOR (string_length, "STRING.LENGTH");
	$DESCRIPTOR (numeric_cli, "NUMERIC");
	$DESCRIPTOR (numeric_symbol, "NUMERIC.SYMBOL");
	$DESCRIPTOR (numeric_length, "NUMERIC.LENGTH");
	$DESCRIPTOR (numeric_display, "NUMERIC.DISPLAY");


// static struct dsc$descriptor message_desc={0,DSC$K_DTYPE_T,DSC$K_CLASS_S,0};
	static char message_buffer[256];
	static struct dsc$descriptor message_desc={sizeof(message_buffer),DSC$K_DTYPE_T,DSC$K_CLASS_S,message_buffer};

	static char date_symbol_buffer[256];
	static struct dsc$descriptor date_symbol_desc={sizeof(date_symbol_buffer),DSC$K_DTYPE_T,DSC$K_CLASS_S,date_symbol_buffer};
	unsigned short result_length;

	static char temp_buffer[256];


//	sda$print ("in display message");

	message_desc.dsc$w_length = sizeof(message_buffer);
	status = cli$get_value(&parm_1, &message_desc, &result_length);

//	printf("status from get_value  = %d\n",status);
//
//	If nothing was passed, just "DISPLAY MESSAGE," then display a blank line
//
	if (status == CLI$_ABSENT) {
		if (strcmp(heading_buffer,"not set") != 0)
		{
			sda$format_heading ("!AZ",heading_buffer);
		}
		sda$ensure(1);
		sda$print ("");
		return;
	}
	if ( !$VMS_STATUS_SUCCESS (status) )  return;

//	printf ("result_length = %d\n",result_length);
//	printf ("dsc$w_length  = %d\n",message_desc.dsc$w_length);heading

	message_desc.dsc$w_length = result_length;

	if (status == STR$_TRU) {
		message_desc.dsc$a_pointer[sizeof(message_buffer)] = '\0';
		message_desc.dsc$w_length = sizeof(message_buffer);
	}

//
// Remove the leading quote, if it is there
//
	if (message_desc.dsc$a_pointer[0] == '\042')
	{
		for (i=0; i < message_desc.dsc$w_length; i++)
		{
			message_desc.dsc$a_pointer[i] = message_desc.dsc$a_pointer[i+1];
		}
		message_desc.dsc$w_length -= 1;
	}

//
// Remove the trail quote, if it is there.
//
	if (message_desc.dsc$a_pointer[message_desc.dsc$w_length - 1] == '\042')
	{
//		sda$print ("we have a quote at the end");
		message_desc.dsc$w_length -= 1;
	}

//
//	Put a null at the end of the text
//
//	message_desc.dsc$a_pointer[message_desc.dsc$w_length  +1] = '\0';
//	message_desc.dsc$w_length += 1;


	status = cli$present ( &date_cli );
	if (status == CLI$_PRESENT )
	{
		status = cli$present ( &date_symbol );
		if (status == CLI$_PRESENT )
		{
			status = cli$get_value ( &date_symbol, &date_symbol_desc, &result_length);
//			sda$print ("We have the date symbol !AS",&date_symbol_desc);
			date_symbol_buffer[result_length] = '\0';
			status = lib$get_maximum_date_length (&date_len);  // #1
			if ( !$VMS_STATUS_SUCCESS (status)) { LIB$SIGNAL(status);}
			struct dsc$descriptor_s date_d = { date_len, DSC$K_DTYPE_T,DSC$K_CLASS_S,date_text};
			status = sda$symbol_value (date_symbol_buffer, (uint64 *)&date_64);
			if (!$VMS_STATUS_SUCCESS (status)) { LIB$SIGNAL(status);}

//
//	If the time is relative then we can use lib$format_date_time, so we
//	just use !%D in sda$fao
//
			if ( *(long long *)&date_64 < 0 )
			{
				sda$fao("!%D",date_text,date_d.dsc$w_length, date_64);
			}
			else
			{
				status = lib$format_date_time(&date_d, date_64,0,&date_len);
				if (!$VMS_STATUS_SUCCESS (status)) { LIB$SIGNAL(status);}
				date_d.dsc$a_pointer[date_len] = '\0';
			}
			sda$fao("!AS !AS",temp_buffer,sizeof(temp_buffer),&message_desc,&date_d);
			memcpy(message_buffer, temp_buffer, sizeof(temp_buffer));
			message_desc.dsc$w_length += date_d.dsc$w_length;
		}
	}

	status = cli$present ( &bold );
	if (status == CLI$_PRESENT )
	{
		sda$fao("!AS1m!AS!AS0m",temp_buffer,sizeof(temp_buffer),&esc_d,&message_desc,&esc_d);
		memcpy(message_buffer, temp_buffer, sizeof(temp_buffer));
		message_desc.dsc$w_length += 8;
	}
	status = cli$present ( &reverse );
	if (status == CLI$_PRESENT )
	{
		sda$fao("!AS7m!AS!AS0m",temp_buffer,sizeof(temp_buffer),&esc_d,&message_desc,&esc_d);
		memcpy(message_buffer, temp_buffer, sizeof(temp_buffer));
		message_desc.dsc$w_length += 8;
	}


	status = cli$present ( &heading );
	if (status == CLI$_PRESENT )
	{
//		sda$print ("Heading was: !AZ",heading_buffer);
		sda$format_heading("!AS", &message_desc);
		sda$fao("!AS", heading_buffer,sizeof(heading_buffer),&message_desc);
//		sda$format_heading("This is my header that is hardcoded in the program");
	} else
	{
		if (strcmp(heading_buffer,"not set") != 0)
		{
			sda$format_heading ("!AZ",heading_buffer);
		}

		sda$ensure(1);
		sda$print ("!AS", &message_desc);
	}
	return;

}

// **************************************************************
void	display_information()
{

	int		i;
	int 		status;

	char outline[512];
	char boottime_text[512];
	char systime_text[512];
  	char hw_name[64];
  	static VOID_PQ  nodename;
  	static GENERIC_64 boottime;
	static GENERIC_64 systime;
	SDA_FLAGS flags;
	const char *flags_msg;
	static int date_len;
	static int boottime_len;
	static int systime_len;


	status = lib$get_maximum_date_length (&date_len);  // #2
	if ( !$VMS_STATUS_SUCCESS (status) )  return;
	struct dsc$descriptor_s boottime_d = { date_len, DSC$K_DTYPE_T,DSC$K_CLASS_S,boottime_text};
	struct dsc$descriptor_s systime_d = { date_len, DSC$K_DTYPE_T,DSC$K_CLASS_S,systime_text};

	sda$get_flags (&flags);
//	flags_msg = "\0";


//	If sda_flags$v_current is set then this is a live system and we can get the hw_name.
//	If none of the flags are set then this is a crash_dump.
//
// sda_flags.sda_flags$v_override	Indicates SDA has been activated with the ANALYZE/CRASH_DUMP/OVERRIDE command
// sda_flags.sda_flags$v_current	Indicates SDA has been activated with the ANALYZE/SYSTEM command or was invoked from the kept debugger during an SCD session
// sda_flags.sda_flags$v_target	        Indicates that SDA was invoked from the kept debugger during an SCD or SDD session or when analyzing a process dump
// sda_flags.sda_flags$v_process	Indicates SDA was activated with the ANALYZE/CRASH_DUMP command to analyze a process dump
// None of the above bits set	        Indicates SDA was activated with the ANALYZE/CRASH_DUMP command to analyze a system dump

	flags_msg = "time at crash\0";
	sda$get_hw_name (hw_name, sizeof(hw_name));

	if (flags.sda_flags$v_current)
	{
		flags_msg = "current time\0";
	}

	status = sda$symbol_value ("SCS$GB_NODENAME", (uint64 *)&nodename);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;
	status = sda$symbol_value ("EXE$GQ_BOOTTIME", (uint64 *)&boottime);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;
	status = sda$symbol_value ("EXE$GQ_SYSTIME", (uint64 *)&systime);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;

	status = lib$format_date_time(&boottime_d,boottime,0,&boottime_len);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;
	status = lib$format_date_time(&systime_d,systime,0,&systime_len);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;

	boottime_d.dsc$a_pointer[boottime_len] = '\0';
	systime_d.dsc$a_pointer[systime_len] = '\0';

//        sprintf ( outline, "Node: %s is a %s, boot time: %-.*s, %s: %-.*s\0",
//		(const char *)nodename, (const char *)hw_name, boottime_len, boottime_d.dsc$a_pointer,
//		(const char *)flags_msg, systime_len, systime_d.dsc$a_pointer);
	sda$fao("Node: !AZ is a !AZ, boot time: !AZ, !AZ: !AZ",outline,sizeof(outline),
		nodename, hw_name, boottime_d.dsc$a_pointer, flags_msg, systime_d.dsc$a_pointer);
//	sda$format_heading("Node: !AZ is a !AZ, boot time: !%D, !AZ: !%D",
//		nodename, hw_name, boottime, flags_msg, systime) ;
	sda$format_heading ("!AZ",outline);

//	sda$print ("node: !AZ", nodename);
//	sda$print ("hw_name: !AZ",hw_name);
//	sda$print ("Boot: !%D", boottime);
//	sda$type ("node: !AZ", nodename);
//	sda$type ("hw_name: !AZ",hw_name);
//	sda$type ("Boot: !%D", boottime);
//
//	printf("printf node %s\n",(const char *)nodename);

	sda$fao("!AZ", heading_buffer,sizeof(heading_buffer),outline);

	sda$ensure(1);
	sda$print ("!AZ",outline);
//	sda$print ("Node: !AZ is a !AZ, boot time: !%D, !AZ: !%D",
//		nodename, hw_name, boottime, flags_msg, systime) ;
	return;
}

// **************************************************************
void	display_gmt()
{

	int 		status;

	char outline[512];
	char gmttime_text[512];
  	static GENERIC_64 gmttime;
	static GENERIC_64 tdf;
	static uint64 symbol_address;
	int auto_dlight_sav;
	static int gmttime_len;
	static int date_len;

	status = lib$get_maximum_date_length (&date_len);  // #3
	if ( !$VMS_STATUS_SUCCESS (status) )  return;
	struct dsc$descriptor_s gmttime_d = { date_len, DSC$K_DTYPE_T,DSC$K_CLASS_S,gmttime_text};


	status = sda$symbol_value ("EXE$GQ_TDF", (uint64 *)&tdf);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;
	status = sda$symbol_value ("SGN$GL_AUTO_DLIGHT_SAV", (uint64 *)&symbol_address);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;
	status = sda$symbol_value ("EXE$GQ_UTC", (uint64 *)&gmttime);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;


	status = lib$format_date_time(&gmttime_d,gmttime,0,&gmttime_len);
	if ( !$VMS_STATUS_SUCCESS (status) )  return;

	gmttime_d.dsc$a_pointer[gmttime_len] = '\0';

//
//	Get the actual value of the long word SGN$GL_AUTO_DLIGHT_SAV
//
	status = sda$trymem ((VOID_PQ)symbol_address, &auto_dlight_sav, sizeof(auto_dlight_sav));
	if ( !$VMS_STATUS_SUCCESS (status) ) return;

	sda$fao ("UTC Time is: !AZ, Timezone Differnential is: !%D, Auto Daylight is: !UW",outline,sizeof(outline),
		gmttime_d.dsc$a_pointer, tdf, auto_dlight_sav) ;
//	sda$format_heading("UTC Time is: !%D, Timezone Differnential is: !%D, Auto Daylight is: !UW",
//		gmttime, tdf, auto_dlight_sav) ;
//	sda$print ("UTC Time is: !%D, Timezone Differnential is: !%D, Auto Daylight is: !UW",
//		gmttime, tdf, auto_dlight_sav) ;

        sda$format_heading ("!AZ",outline);
        sda$fao("!AZ", heading_buffer,sizeof(heading_buffer),outline);

	sda$ensure(1);
	sda$print ("!AZ",outline);

	return;

}

// **************************************************************
void    display_page()
{
//	sda$format_heading ("This is a heading hardcoded in the page routine");

	if (strcmp(heading_buffer,"not set") != 0)
	{
		sda$format_heading ("!AZ",heading_buffer);
	}

	sda$new_page ();
}


// **************************************************************
void    display_help()
{
	static char quote_buff[2];
	struct dsc$descriptor_s quote_d = { 2, DSC$K_DTYPE_T,DSC$K_CLASS_S,quote_buff};

	quote_buff[0] = '\042';
	quote_buff[1] = '\0';
	quote_d.dsc$w_length = 2;

	if (strcmp(heading_buffer,"not set") != 0)
	{
		sda$format_heading ("!AZ",heading_buffer);
	}

	sda$ensure(32);

        sda$print ("DISPLAY");
	sda$print ("                    Keyword to start the DISPLAY extension, the full command");
        sda$print ("                    must be entered. If no subcommand is added then nothing");
        sda$print ("                    is done.");
        sda$print ("");
        sda$print ("Subcommands");
        sda$print ("-----------");
        sda$print ("DISPLAY MESSAGE [!ASmessage!AS]", &quote_d, &quote_d);
	sda$print ("                    Accepts a quoted text message to display, can be shorted ");
        sda$print ("                    to M. If no parameter is passed then the command displays");
        sda$print ("                    a blank line. If a quoted text is passed then the text");
        sda$print ("                    is displayed. If no quotes are passed then the uppercase");
        sda$print ("                    text is displayed.");
        sda$print ("");
	sda$print ("DISPLAY MESSAGE/HEADER !ASheader!AS", &quote_d, &quote_d);
	sda$print ("                    Sets the SDA header to be the quoted text. ");
	sda$print ("");
        sda$print ("DISPLAY INFO");
	sda$print ("                    Displays the nodename, system type, boot time and current");
        sda$print ("                    time. The command can be shorted to I. The command also");
        sda$print ("                    sets the SDA header.");
        sda$print ("");
        sda$print ("DISPLAY GMT");
	sda$print ("                    Displays the current UTC time, timezone differential and ");
        sda$print ("                    Auto Daylight flag. This can be shorted to G. The command");
        sda$print ("                    also sets the SDA header.");
        sda$print ("DISPLAY PAGE");
	sda$print ("                    Starts a new page.");
        sda$print ("");
        sda$print ("DISPLAY HELP");
	sda$print ("                    Displays this help message.");
        sda$print ("");

	return;

}
