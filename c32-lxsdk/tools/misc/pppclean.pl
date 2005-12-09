#!/usr/bin/perl

# partial pre-processor. allow for cleaner writing of pre-processing
# constructs.
#
# every line that starts with "#!" will be processed and translated
# unknown commands are dropped.

$E="[\\s\\t]*//#"; # ask for an erasure of the line by "make clean"
#$K=" //#!$c\n"; #ask for the line to be kept by "make clean"
#$A="\(([a-z]*)\)"; #anything without parentheses between ( and ) 

$FCT = "__FCT_TYPE";
$LST = "KOLIST_ITEM_TYPE";
$F8L = "__FAIL_LEAVE\\(x\\)";
$RET = "__FAIL_RETURN\\(x\\)";
$EV  = "__ERRVAR";

%translation = 
  ('type' => "^(.*[^\\s\\t]+)$E!type\r?\$",
   'list' => "^#define $LST (.*[^\\s\\t]+)$E!list\r?\$",
   'error' => "^#define $RET \\{ .* x; goto ([a-zA-Z0-9_]+);}$E!error\r?\$",
   'errvar' => "#define $EV ([^=]+)=$E!errvar\r?\$",
  );

foreach $file (@ARGV) {
  @out=();
  $changes=0;
  $backup=$file;

  $backup=~ s/(([^\/]*\/)*)([^\/]+)/$2.ppp.$3/;

  print stderr  "partial preprocessing on $file:";
  open(INPUT,$file) or do { print stderr "cannot open"; next; };
  while (<INPUT>) {
    if (/\/\/\#\!([a-z]+)\r?$/) {
      #the line must be added to the last "#! line under construction.
      $c=$1;
      $pattern=$translation{$c};
      print stderr "<$_--$pattern>:";
      if (/$pattern/) {
	print stderr "$c($1)";
	$temp.=",$c($1)" if $temp;
	$temp="#!$c($1)" if !$temp;
	next;
      } 
    }
    next if /\/\/\#\r?$/;
    if ($temp) {
      push out, $temp."\n";
      $temp="";
    }
    do {push out,"#!!\n"; next;} if /\/\/\#\!\!\r?$/;


    push out,$_;
  }
  close(INPUT);
  if (open(OUTPUT,">$file")) {
    print stderr "translated\n";
    foreach (@out) {
      print OUTPUT;
    }
  } else {
    print stderr "no changes\n";
  }

#  print stderr "checking for backup file ($backup)\n";
#  system "rm $backup" if 
#    ($ENV{OSTYPE} eq "linux" && !(-e "$backup")) ;

}
print stderr "all done\n";

