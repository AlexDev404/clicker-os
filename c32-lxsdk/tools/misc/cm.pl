#!/usr/bin/perl
# this is the tokenizer filter. It will read the input stream and
# extract syntactic blocks that can be parsed independently.

# - strings and quotes are collected as single elements
# - words are identified and isolated

use IO::Handle;
use strict;

my $QUIET=!($ENV{PPP_VERBOSE}=~/codemonkey/);
my $WAITK=$ENV{PPP_WAITKEY};
my @lastlineno=();

$ENV{CMPLUGINS}="$ENV{CLICKER}/kernel/plugins" 
  if !exists $ENV{CMPLUGINS};

push @INC, "$ENV{CLICKER}/tools/misc";
#print STDERR "path @INC";

my %option_names=
  ("help" => "show this helps", 
   "plug" => "defines a comma-separated list of"
   ." plugins that should be used",
   "out" => "names the default output file",
   "autoprefix" => "names each output file as <prefix>inputfile",
   "-x" => "<stream>=<file>: catch a specific output"
   ." <stream> into a specific <file>."
  );

my %options=
  ("out" => "untitled.out",
   "indent" => "   ",
  );

# keeps track of what plugins are loaded.
my %plugins=();

my %opt_handlers=
  ( "plug" => sub {
      my @plugins = split /,/,shift;
      foreach (@plugins) {
	-x $_ and do {
	  do $_ or die "### plugin $_ cannot be found";
	  $plugins{$_}='(args)';
	};
      }
    },
    "-h" => sub {
      print STDERR "usage: cm [options] <input file(s)>\n";
      print STDERR "if multiple input are provided, each is processed separately\n";
      foreach (keys %option_names) {
	print "$_\t$option_names{$_}\n";
      }
    },
  );

# this is the list of 'root files' that we have to process.
my @input=();

while (@ARGV) {
  $_=shift @ARGV;
  if (exists $opt_handlers{$_}) {
    $opt_handlers{$_}(shift @ARGV);
  } elsif (exists $option_names{$_}) {
    $options{$_}=shift @ARGV;
  } elsif (-r $_) {
    push @input,$_;
  } else {
    die "### unrecognized option/invalid file $_";
  }
}


our $context=
  {"name"=>"/* top-level */",
   "init"=>[],
   "body"=>[],
   "cleanup"=>[],
   "hooks"=>{},
   "naked"=>"top level",
  };

# this is the collection of tokens we have so far.
# each token is a pointer to a hash which has at least 'type' and 'content'
my @running=();
  
# list of tags for the @running list.
# each item in the list is an array with [handler, tagname, offset]
my @tagged=();

# a list of file handles to be processed. @include may force
# the tokenizer to read from another file and then come back.
my @files;

# how much we should indent the generated text so that it's not too ugly
my $indent="";

# how many nested lists are there atm.
my $lists_depth=0;

die "### no input files" if !@input;

my $nicein="";
foreach my $in (@input) {
  $context={name=>$in,
	    init=>[],
	    body=>[],
	    cleanup=>[],
	    hooks=>{},
	   };

  if (exists $options{autoprefix}) {
    $in =~ m:(.*)/([^/]+):;
    my ($dirname,$basename)=($1,$2);
    $nicein=$basename;
    $options{out}=$dirname.'/'.$options{autoprefix}.$basename;
    $context->{name}=$basename;
#    print STDERR "batch transcoding $in => $options{out} ...";
    do {
      print STDERR "$options{out} up to date\n";
      next;
    } if (stat $options{out})[9] > (stat $in)[9];
  } else {
    $nicein=$in;
  }

  # this is the context hash. !name gives the context's name and !up
  # is a reference towards the upper level hash (if exists)
  # - init, body and cleanup are list for completed translations
  # - hooks is a hash of 'taggers'. Each hook name is the name of
  #   a WORD that will trigger the tagging of the @running list.
  #   the value associated is a [handler, tagname] list.

  my $fhin=new IO::Handle;
  open $fhin,"<$in" or die "### cannot open input file $in\n";
  @files=($fhin); @running=(); $indent=""; @tagged=();

  

  $_=&get_input();

  # here comes the 'main tokenizer' loop. It gets input from the 
  # input stream(s) and calls the 'process()' function as soon
  # as it has something clean (long constructs like strings and
  # comments extirped) ready to pass ...

  # this function also handles 
  while (defined $_) {
    my ($prefix,$insert,$suffix)=&parse_input($_);
    $context->{lineno}=$fhin->input_line_number;
    &process($prefix,("#line ",$fhin->input_line_number,"\"$nicein\""));
    push @running, {type=>'LITT', content=>$insert} if $insert;
    do {
      print STDERR "\nCTX=(".$context->{name}.",".$context->{naked}.")";
      print STDERR "\nBODY> ". join("",@{$context->{body}}) ."\n";;
      print STDERR "STK>";
      foreach (@running) {
	print STDERR $_->{type}.":".$_->{content}." " ;
      } 
    } if !$QUIET;
    $_=$suffix?$suffix:&get_input();
    my $wait=<STDIN> if $WAITK;

  }

  foreach (@{$context->{terminators}}) {
    print STDERR "[/$_->[0]]" if $ENV{PPP_VERBOSE}=~/loading/;
    &{$_->[1]}('TERMINATED');
  }

  open OUT,">$options{out}" or die "### cannot open output file";
  $"='';
  print OUT "/* -- initialisation -- */\n";
  &print_output('init');

  print OUT "/* -- body -- */\n";
  &print_output('body');

  if (@running) {
    print OUT "/* -- trailing input: ".join(" ",&return_code(\@running))."-- */\n";
    print OUT &flatten(\@running);
  }

  print OUT "/* -- cleanup -- */\n";
  &print_output('cleanup');
}
exit 0;

sub print_output {
  my $key=shift;
  my ($last,$here)=(0,0);
  foreach my $e(@{$context->{$key}}) {
    foreach (split /\n/,$e) {
      if (/#line\s+(\d+)/) {
	$last=$here;
	$here=$1;
	next if $here==$last;
      } else {
	$here++;
      }
      #the 'hash' rule is mandatory to keep things working with the preprocessor
      s/^\s*#/\#/g;
      # but those other rulez are just here for prettyness...
      s/\s*\(/(/g if !/^#/;
      #    s/\s*,/,/g;
      print OUT "$_\n";
    }
  }
}

# STEP 0 : gather line from input 
#returns the current line of the current file.
# we process directives on the fly
sub get_input {
  my $fh=$files[-1];
  my $ln=<$fh>;
  
  while (!defined $ln && @files) {
#    $QUIET or print STDERR "switching to input file $files[-1]\n";
    $fh=pop @files;
    $ln=<$fh>;
  }
  chomp $ln if defined $ln;

  $ln =~ /^\@plugin[\s\t]+(".*")$/ and do {
    my @toload=split /,/,$1;
    
    foreach (@toload) {
      s/"(.*)"/$1/;
      -r "$ENV{CMPLUGINS}/$_" or die "### no such plugin $_";
      $QUIET or print STDERR "[processing plugin $_: ";
      do "$ENV{CMPLUGINS}/$_" or die "### plugin $_ cannot be applied ($!, $@)";
      $plugins{$_}=$context->{name};
      $QUIET or print STDERR "ok]\n";
    }
    $ln=&get_input();
  };

  $ln =~ /^\@include "(.*)"$/ and -r $1 and do {
    $fh=new IO::Handle;
    open($fh,"<$1") or die "### cannot include file $1";
    push @files,$fh;
    $QUIET or print STDERR "[including file $1]\n";
    $ln=&get_input();
  };

  return $ln;
}

#STEP 1
# this is a dirty-work part. This function receives a line of
# input and will extract 'long tokens' appart (like strings, 
  # character constants, etc), returning them as the 'insert'.
  # - IF A LONG TOKEN IS DETECTED,
  #    returns (prefix, insert, suffix) where "prefix" is the
  #    plain text before the long token, "insert" is how the
  #    long token should be used and "suffix" is unprocessed
  #    text after the long token.
  # - IF NO LONG TOKEN IS DETECTED
  #    returns the whole line in '$prefix'.
sub parse_input {
  my ($prefix, $suffix, $separator);

  if (m:^#(.*):) {
    my $insert=$_;
    while ($insert=~/(.*)\\$/) {
      $insert=$1 . &get_input();
    }
    return ('',"\n".$insert."\n",'');
  }

  # try to isolate as much 'non-separated' stuff as possible
  # separation occurs on a ', ", // or /* token. 
  if (m:(.*?)('|"|//|/\*)(.*):) {
    $prefix=$1; $separator=$2; $suffix=$3;

    if ($separator eq "'") {
      # character constant
      while (! ($suffix=~/(.*?)'(.*)/)) {
	$suffix.=&get_input();
      }
      $suffix=~/(.*?)'(.*)/;
      return ($prefix, "'$1'", $2);
    } elsif ($separator eq '"') {
      #string 
      # this REGEXP has troubles whith "|/-\\|/-\\" ...
      #      while (! ($suffix=~/^"/ || $suffix=~/(.*?[^\\])"(.*)/)) {
      
      # trick is to allow any escaped char (\\.) and to reject quote
      # We also ne to reject escaping char from 'not quote' or the
      # escaped char may not work for \" :P

      while (! ($suffix=~/^"/ || $suffix=~/(([^"\\]|[\\].)*)"(.*)/)) {
	$suffix.=&get_input();
      }

      if ($suffix=~/^"(.*)/) {
	return ($prefix,'""',$1);
      } else {
#	$suffix=~/(.*?[^\\])"(.*)/;
#	return ($prefix, "\"$1\"", $2);
	$suffix=~/(([^"\\]|[\\].)*)"(.*)/;
	return ($prefix, "\"$1\"", $3);
      }
    } elsif ($separator eq '//') {
      #single-line comment
      return ($prefix, "", "");
    } elsif ($separator eq '/*') {
      #multi-line comment
      while (! ($suffix=~m:(.*?)\*/(.*):)) {
	$suffix.=&get_input();
      }
      $suffix=~m:(.*?)\*/(.*):;
      return ($prefix,"",$2);
    }
  } else {
    return ($_,"","");
  }
}

my @lineno;

# STEP 2
#every time we have 'clean' string on the input, we call this
# to translate them into tokens, and eventually process those tokens.
sub process {
  my $input=shift;
  my $l;

  @lineno=@_;

  while ($input) {


    $input =~ s/^[\s\t]+//;
    $l = length $input;
    # each 'word' is extracted and check for hooks.
    if ($input =~ s/^([a-zA-Z_@\$][0-9a-zA-Z_]*)[\s\t]*//) {
      my $handler = &lookup_hooks($1);
      if ($handler) {
	
	push @tagged, [$$handler[0], $$handler[1], $#running+1];
	push @running, {type=>'TAGG', content=>$1, entry=>$#tagged};
      } else {
	push @running, {type=>'WORD', content=>$1};
      }
    }

    #nothing special to be done with numbers ...
    push @running, {type=>'NUMB', content=>$1} if
      $input =~ s/^([0-9]x?[0-9a-fA-F\.]*U?L?L?)[\s\t]*//;


    # marks that we have a start of list ...
    # <WORD>(...) is a function. let's type it as such.
    # note that this doesn't happens for <TAGG>(...)
    if ($input =~ s/^\([\s\t]*//)  {
      $running[-1]->{type}='FUNC'
	if @running && $running[-1]->{type} eq 'WORD';
      push @running, {type=>'SLST'};
      $lists_depth++;
    }


    # and now, the list is completed: we collect back the items
    # we had and insert them into a 'list' item.
    do {
      $input=&process_list($input);
      $lists_depth--;
    } if $input =~ /^\)/;

    # this is the end of an instruction. A common place for
    # checking tags and apply translations if necessary ...
    # once translations have occured, lists are flattened
    # and the result is written to the current block's body.
    do {
      &process_instruction($input);
    } if $lists_depth==0 && $input=~s/^;//;


    if ($lists_depth>=0 && $input=~s/^;[\s\t]*//) {
      push @running, {type=>'LSEP', content=>';'};
    }

    # we now have a 'new block ...'
    # we create it, process any tag and use the remaining 
    # 'running' data as the block's name...
    if ($input=~s/^\{[\s\t]*//) {
      if (not $lists_depth) {
	&process_block_start($input);
      } else {
	push @running,{type=>'LSEP',content=>'{'};
      }
    }

    # the block is complete. We can now add the 'template'
    # to the upper block's body.
    if ($input=~s/^\}[\s\t]*//) {
      if (not $lists_depth) {
	&process_block_end($input);
      } else {
	push @running,{type=>'LSEP',content=>'}'};
      }
    }
    push @running, {type=>'LSEP', content=>','}
      if ($input =~ s/^,[\s\t]*//);
    
    if ($l == length $input) {
      $input =~ s/([^\s\ta-zA-Z_0-9\(\)\{\},;]+)[\s\t]*//;
      push @running, {type=>'OPER', content=>$1};
    }
#    print STDERR $#running."<<$input ($l,".length($input)."\n";
  }
  return $input;
}


sub process_list {
  my $input=shift;
  my $list_content=[];
  while (@running && $running[-1]->{type} ne 'SLST') {
    unshift @{$list_content}, pop @running;
    die "### missing start of list" if !@running;
  }
  pop @running;
  push @running, {type=>'LIST', content=>$list_content};
  
  # we had tags in the list. We need to update the 'tag entries'
  # they refer to so that they carry the 'deep references' within lists.
  #
  # example:
  # STK>  [i]SLST [i+1]TAGG(0):x [i+2]LSEP:, [i+3]TAGG(1):y
  # corresponds to @tagged: [[@i+1], [@i+3]]
  # and is translated into
  # STK>  [i]LIST(0,1)
  # with @tagged: [[@i,1], [@i,3]]
  my @list_entries=();
  my $i=0;

  foreach my $item (@{$list_content}) {
    # tagged elements have an 'entry' field that give the slots used in @running.
    my @tagz=exists $item->{entry}?split /,/,$item->{entry}:();

    if (@tagz && $item->{type} ne 'LIST') {
      # this is a first-seen tag. check it in list context
      my ($hook_name, $hook_handler, $tag_index) = 
	@{$tagged[$tagz[0]]};	
      if (&$hook_handler('LIST', $hook_name, $i, $list_content)) {
	# clearing tag 
	$tagged[$tagz[0]][2]=-1;
	@tagz=();
      }
    }
    foreach (@tagz) {
      push @list_entries,$_;
      if ($tagged[$_][2]=~/:/) {
	# the tag was already a deep-reference
	$tagged[$_][2]=~s/^[^:]+:(.*)/$#running:$i:$1/;
      } else {
	# the tag was a flat reference and we make it deep.
	$tagged[$_][2]=$#running.":".$i;
      }
    }
    $i++;
  }
  $running[-1]->{entry}=join ',',@list_entries
    if @list_entries;
  $input=~ s/^\)[\s\t]*//;
  return $input;
}

sub process_instruction {
  my $input=shift;

  push @running, {type=>'EOI',content=>''};
  my $tokens=@tagged?(&process_tags('INSTR')):1;

  # the catch-all-instruction hook (if needed, use with care)
  &{$context->{default}}('INSTR','',0,\@running)
    if exists $context->{default};

  my $flat=&flatten(\@running);
  push @{$context->{body}}, "@lineno\n" if $flat;
  push @{$context->{body}}, $indent . $flat . ($tokens?";\n":"\n");
}

sub process_block_start {
  my $input=shift;

  push @{$context->{body}}, "@lineno\n";
  &create_new_block();

  $context->{indent}=$indent;
  $indent.=$options{indent};
  push @running, {type=>'SBLK', content=>''};
  if (@tagged) {
    &process_tags('BLOCK');
    push @{$context->{upper}->{body}},&flatten(\@running);
  } else {
    $context->{name}=&flatten(\@running);
  }
}

sub process_block_end {
  my $input=shift;
  my $upper = $context->{upper};
	
  # blocks like enums, structure initialization, etc. does not
  # end with an instruction, so we need to operate on remaining
  # things in such cases ...
  &process_tags('EBLCK') if @tagged;
  push @{$context->{body}}, $indent . &flatten(\@running);
  &{$context->{whendone}} if exists $context->{whendone};
  
  push @{$upper->{body}}, $context->{indent} . $context->{name}. "{\n"
    if !$context->{naked};
  print STDERR "context $context->{name} closed: @{$context->{init}}\n" if $context->{name}=~ /\/\*/;
  push @{$upper->{body}}, join("\n$indent",@{$context->{init}})."\n";
  push @{$upper->{body}}, "@{$context->{body}}\n";
  push @{$upper->{body}}, join("\n$indent",@{$context->{cleanup}})."\n";
  push @{$upper->{body}}, $context->{indent}."}\n"
    if !$context->{naked};
  $indent=$context->{indent};
  $context=$upper;
}


# receive the name of a symbol and check if there's any hook for it
# in the current contexts stack. If any, the hook is returned.
sub lookup_hooks {
  my $symbol=shift;
  my $ctx=$context;
  my $hook="";

#  $QUIET or print STDERR "looking up $symbol:";  
  while (!$hook && $ctx) {
#    $QUIET or print STDERR "[".(keys %{$ctx->{hooks}})."]";
    $hook=$ctx->{hooks}->{$symbol} 
      if exists $ctx->{hooks}->{$symbol};
    if (exists $ctx->{upper}) {
      $ctx=$ctx->{upper};
    } else {
      $ctx="";
    }
  }
  $hook="" if $hook && !@{$hook};
#  $QUIET or print STDERR $hook?"< @{$hook} >\n":"\n";
  return $hook;
}

#okay. Now we get a @running list that has been @tagged. Let's process
# tags in sequence and see what we can do with them...
#
# the function is passed a string that tells the 'context' in which the
# processing occurs (end of an instruction, start of a block or whatever).
#
# discarded tags (due to list tags) have index==-1 and are no longer processed.
sub process_tags {
  my $mode=shift;
  my $ret=1;
  
  while (@tagged) {
    my ($hook_name, $hook_handler, $tag_index) = @{shift @tagged};
    next if $tag_index == -1;
    $ret&=&$hook_handler($mode, $hook_name, $tag_index, \@running);
  }
  return $ret;
}



# scans a list and makes a flat string out of its content,
# diving recursively into 'lists' that are there...
# BEWARE : flattening flushes the list.
sub flatten {
  my $lst = shift;
  my @flat;
  while (@{$lst}) {
    my $item = shift @{$lst};
    if ($item->{type} eq 'LIST') {
      push @flat, ($item->{naked}?"":" ( ")
	.&flatten($item->{content}).
	  ($item->{naked}?"":" ) ");
    } else {
      push @flat, $item->{content};
    }
  }
  return join(" ",@flat);
}

sub makeflat {
  my $lst = shift;
  my @flat;
  foreach my $item (@{$lst}) {
    if ($item->{type} eq 'LIST') {
      push @flat, " ( ".&makeflat($item->{content})." ) ";
    } else {
      push @flat, $item->{content};
    }
  }
  return join(" ",@flat);
  
}

# simply introduces a new context and chains it with the current one.
sub create_new_block {
  my $new_context=
    {  name=>"",
       upper=>$context,
       init=>[],
       body=>[],
       cleanup=>[],
       hooks=>{},
    };
  $context=$new_context;
}

sub return_code {
  my @strlst=();
    my $coderef=shift;
  push @strlst, "[";
  foreach my $i (@{$coderef}) {
    push @strlst, $i->{type}.":";
    if ($i->{type} eq 'LIST') {
      return_code($i->{content});
    } else {
      push @strlst, $i->{content};
    }
  }
  push @strlst, "]";
  return @strlst;
}


sub dump_code {
  my $coderef=shift;
  print stderr "[";
  foreach my $i (@{$coderef}) {
    print stderr $i->{type}.":";
    if ($i->{type} eq 'LIST') {
      dump_code($i->{content});
    } else {
      print stderr $i->{content};
    }
  }
  print stderr "]";
}


# test environment variable and tell if a given unit should report messages.
sub quiet {
  my $unit=shift;
  print STDERR "[$unit]" if $ENV{PPP_VERBOSE}=~/loading/;
  return 0 if $ENV{PPP_VERBOSE}=~/$unit/;
  return 1;
}
