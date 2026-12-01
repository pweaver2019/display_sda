# DISPLAY SDA

This is a SDA extension to display text and fields. Useful for documenting what was done during an ANALYZE/SYSTEM session.

## History
I am not a C programmer, I decided to write this to because I thought it was a useful SDA extension and to learn a bit about C. 

## Usage

The basic syntax is

    SDA> DISPLAY MESSAGE text [/BOLD | /REVERSE ] [/DATE=SYMBOL=symbol] [/STRING=(SYMBOL=symbol, LENGTH=length)] [/NUMERIC=(SYMBOL=symbol, LENGTH=length, DISPLAY=[DECIMAL, HEXADECIMAL, OCTAL] )]
    SDA> DISPLAY GMT   ! Displays the date/time, time zone differential and Auto Daylight setting
    SDA> DISPLAY INFORMATION  ! Displays the node name, boot time, and current time and sets the report heading
    SDA> DISPLAY MESSAGE/HEADING "new heading for report" ! Sets the report heading, note that DISPLAY INFO will reset it
    SDA> DISPLAY PAGE  ! Start a new page
    SDA> DISPLAY HELP  ! gives a brief help page

Note that /STRING and /NUMERIC are defined in the .CLD but the code to handle those was never written. 
Here are some examples.

    SDA> display message /bold "EXE$GQ_SYSTIME - Current System Time" /date=symbol=EXE$GQ_SYSTIME
    SDA> display message "EXE$GQ_TODCBASE - Time the clock was last adjusted" /bold /date=symbol=EXE$GQ_TODCBAS
    SDA> display message "Notice bit 2 is set!" /reverse
    SDA> display message heading "System dump for customer_name started at "/date=symbol=EXE$GQ_SYSTIME

## Install

Copy the files in this repository into a directory on your system. Then use the command "@DISPLAY$SDA"
This command will create a logical named DISPLAY$SDA pointing at the image. Each time you log in you must create this logical, or the other option is to use the command "COPY DISPLAY$SDA.EXE SYS$LIBRARY:" The copy command will make DISPLAY available to all users on the system.


