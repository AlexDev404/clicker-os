# informations about the services, interfaces and methods are stored in
# a dbm file built from the .IDL files ...

use Tokens::Filter;
use Tokens::Context;
use Tokens::Initialize;

$ENV{C32QUIET} or print STDERR "[client.pl]";
$QUIET=exists $ENV{C32QUIET}?$ENV{C32QUIET}:1;

my $export_file_name=".exports";
$export_file_name=$ENV{CMSYMBOLS_EXPORT_FILE}
  if exists $ENV{CMSYMBOLS_EXPORT_FILE};

dbmopen %kdsidl,"$ENV{CLICKER}/.kdsidl",0444 or 
  die "cannot access kds/idl binary database";

my $ctx=new Tokens::Context('CLIENT');

$ctx->sethook(\&client_using_hook,'using');
$ctx->sethook(\&client_declaration_hook,'client');
$ctx->sethook(\&server_hook,'server');
$ctx->sethook(\&module_initialize,'@init');
$ctx->terminator(\&write_back_exports);

# lists the clients we've met. 
%kdefClient=();

# lists the servers we've met
%kdefServer=();

# for each service, what's the list of interface used.
%kdefService=();
true;

sub write_back_exports {
  unshift @{$context->{init}}, "#include <sys/global.h>\n";
  unshift @{$context->{init}}, "#include <api/kernel.api>\n"
    if exists $ENV{module};

  dbmopen %exports, $export_file_name, 0600;

  $QUIET or print STDERR "writing exports for $context->{name}\n";

  my @inits=Tokens::Initialize::listall();
  if (@inits) {
    $exports{"init-$context->{name}"}=join '@@@', @inits;
    $exports{"init-decl-$context->{name}"}=join '@@@', 
      Tokens::Initialize::listall_decls();
  }

  $exports{"clients-$context->{name}"}=join ',', keys %kdefClient;
  $exports{"servers-$context->{name}"}=join ',', keys %kdefServer;

  my @svc_list=();
  foreach my $s (keys %kdefService) {
    foreach (keys %{$kdefService{$s}}) {
      push @svc_list, "$s:$_";
    }
  }
  $exports{"service-$context->{name}"}=join ',', @svc_list;

  foreach (keys %kdefClient) {
    $exports{$_}=$kdefClient{$_};
  }

  foreach (keys %kdefServer) {
    $exports{$_}=join ',', @{$kdefServer{$_}->{interface}};
    $exports{"prefix-$_"}=join ',', @{$kdefServer{$_}->{prefix}};
    $exports{"details-$_"}=join ',', @{$kdefServer{$_}->{details}};
    $exports{"details-decls-$_"}=join "\n", @{$kdefServer{$_}->{"details-decls"}};
  }
    
#  print STDERR keys %kdefClient;
#  print STDERR keys %kdefServer;
#  print STDERR keys %kdefService;

  %kdefClient=();
  %kdefServer=();
  %kdefService=();
}


sub check_service {
  my $code=shift;

  my $service=  $code->content(1);
  my $interface=$code->content(3);
  my $prefix=   $code->content(5);

  $service=~s/"(.*)"/$1/;
  my $apiname=  $kdsidl{"whereis-$service"};

  $apiname or die "service '$service' isn't known\n";

  $kdsidl{$service}=~ /$interface/ or 
    die "no interface '$interface' in $apiname, $service\n";

  my $svc=$kdsidl{"macro-$service"};
  $svc or die "no macro for $service";

  $kdefService{$service}={} if (!exists $kdefService{$service});
  
  if (! ($context->{kds_api}=~ /$apiname/) ) {
    # we cannot simply rewrite $code->content as we may have modifiers like
    # 'extern ...' in front of client ... command :(
    # but we also need to keep the $api where it is (so that we don't break
    # any fine-tuned dependencies)
    $context->{kds_api}.=$apiname;
    push @{$context->{body}}, "#include $apiname\n";
  }
  $code->content(0,"");

  return ($service, $interface, $prefix, $svc);
}

sub write_prefix {
  my ($service, $interface, $prefix, $svc)=@_;
  
  while ($interface) {
    unshift @{$context->{init}},"#define __\U$svc\E".
      "_\U$interface\E_PREFIX(x) $prefix##x\n";
    $interface=$kdsidl{"base-$service:$interface"};
  }
}


# we saw a 'server "<service>" { ... } block.
# reminder: as this is a BLOCK mode, it'll be evaluated in the new context.
# we can't do much things by now but recording that we have another server
# in the current file for a given service.
sub server_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $mode eq 'BLOCK' or die "unexpected 'server' in mode '$mode'";

  die "'server' in context ".$ctx->names." is not allowed"
    if exists $context->{upper}->{upper};

  if ($code->match(0,qw(THIS LITT SBLK))) {
    my $service=$code->content(1);
    $service =~ s/"(.*)"/$1/;

    $context->{servername}=$context->{upper}->{name};
    $ctx->sethook(\&server_vars_hook,'with');
    $ctx->sethook(\&server_control_hook,'on');
    $ctx->sethook(\&server_implements_hook,'implements');

    $context->{servername}=~s/\.c//;
    $context->{servername}.=keys %kdefServer;
    $kdefServer{$context->{servername}}={};

    $context->{servicename}=$service;
    $context->{naked}='server';
    $code->content(0,'','');
  } else {
    die "invalid construct with 'server'";
  }
}

sub server_vars_hook {
  my %vars=(queue=>"kQueue", thread=>"kThread");
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  
  if ($mode eq 'INSTR') {
    my $servicename=$context->{servicename};
    my $servername=$context->{servername};
    if ($code->match(0,qw(THIS WORD WORD OPER:= LITT))) {
      my $type=$code->content(1);
      my $var=$code->content(2);
      my $val=$code->content(4);
      
      $QUIET or print STDERR "processing declaration of variable $var for $servername\n";
      
      exists $vars{$type} or 
	die "invalid with-var statement ".$code->show;
      push @{$kdefServer{$servername}->{details}},
	"$type\_name : $val, $type\_target: & $var";
      push @{$kdefServer{$servername}->{"details-decls"}},
	"extern struct $vars{$type}* $var;";
      $code->content(0,'',"struct $vars{$type}*",$var,'','');
      return 1;
    } else {
      die "invalid construct with 'with'".$code->show;
    }
  } else {
    die "cannot use 'on' in '$mode' mode".$code->show;
  }

}

# now we have 'on <control method> (<args>);' or 
#             'on <control method> (<args>) { <code> }'
sub server_control_hook {
  my %controls=(
		wakeup=>'wk', sleep=>'slp',
		open=>'open',	close=>'close',
		respawn=>'respawn'
	       );

  my %ctrltypes=(
		 wakeup=>'void', 
		 sleep=>'void',
		 open=>'kStatus',	close=>'kStatus',
		 respawn=>'kStatus'
	       );
  
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  
  if ($mode eq 'BLOCK') {
    my $servicename=$context->{upper}->{servicename};
    my $servername=$context->{upper}->{servername};

    if ($code->match(0,qw(THIS FUNC LIST))) {
      my $event=$code->content(1);

      $QUIET or print STDERR "processing declaration of event $event for $servername\n";

      exists $controls{$event} or 
	die "invalid on-event statement ".$code->show;
      push @{$kdefServer{$servername}->{details}},
	$controls{$event}.":__$servername\_$event";

      push @{$kdefServer{$servername}->{"details-decls"}},
	"$ctrltypes{$event} __$servername\_$event();";

      $code->content(0,$ctrltypes{$event},"__$servername\_$event");
#      $context->{name}="event: $event";
    } else {
      die "invalid construct with 'on'".$code->show;
    }
  } else {
    die "cannot use 'on' in '$mode' mode".$code->show;
  }
}

# now we have 'implements <interface> { ... }

sub server_implements_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $mode eq 'BLOCK' or die "unexpected 'implements' in mode '$mode'";

  die "client in context $context->{name} is not allowed"
    if !exists $context->{upper}->{servicename};

  if ($code->match(0,qw(THIS WORD SBLK))) {
    $ctx->inherits qw(servicename servername);

    $context->{interface}=$code->content(1);
    $context->{naked}='implements';
    $code->content(0,"/* methods for $context->{servicename}:$context->{interface} */",'','');

    $context->{prefix}=
      $kdefService{$context->{servicename}}->{$context->{interface}};

    my $servername=$context->{servername};
    $QUIET or print STDERR "processing '$servername'\n";

    push @{$kdefServer{$servername}->{interface}},
      "$context->{servicename}:$context->{interface}";
    push @{$kdefServer{$servername}->{prefix}},
      $context->{prefix};

    $context->{hooks}->{method}=['CLIENT.METHODS', \&method_hook];
    $context->{hooks}->{message}=['CLIENT.MESSAGE', \&method_hook];

  } else {
    print STDERR $code->show."\n";
    die "invalid construct with 'implements'";
  }
}


# we have 'method <name>(
sub method_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  if ($mode eq 'BLOCK') {
    $ctx->inherits qw(prefix interface servername);

    die "'method' not allowed out of 'implements' block"
      if !exists $context->{interface};


    my $prefix=$context->{prefix};

    $prefix or die "no prefix in $context->{servername}";

    if ($tagname eq 'CLIENT.METHODS') {
      $code->match(0,qw(THIS FUNC LIST SBLK)) or 
	die "invalid construct with 'method':".$code->show;
      
      my $mthname=$code->content(1);
      $context->{method}=$mthname;
      $code->content(0,'kdsError',"_$prefix\_$mthname");
    }
    if ($tagname eq 'CLIENT.MESSAGE') {
      $code->match(0,qw(THIS WORD)) or 
	die "invalid construct with 'message':".$code->show;

      my $mthname=$context->{method};
      $code->content(0,"struct $prefix\_$mthname\_msg*");
    }
  }
}




# we saw a 'using "<service>":<interface> = prefix;'
# this means the api should be included and the prefix defined, but
# that we don't especially have a client required. This is rather
# used when a server will be defined.

sub client_using_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  die "'using' in context $context->{name} is not allowed"
    if exists $context->{upper};

  if ($code->match(0,qw(THIS LITT OPER:: WORD WORD:as WORD))) {
    my ($service, $interface, $prefix, $svc)=&check_service($code);
    $code->content(1,'','','','','');

    &write_prefix($service,$interface,$prefix,$svc);

    $kdefService{$service}->{$interface}=$prefix;

  } else {
    print STDERR  $code->show."\n";
    die "invalid construct with 'using'\n";
  }
  return 0;
}

# we saw a 'client "<service>":<interface> = prefix;'
# - just check the kdsidl to make sure we have the appropriate <api> file
#   included, the proper prefix defined, etc.
# - replace the line by a proper C declaration, using the prefix as expected.
# - insert the appropriated initialization code in 'export' stream.
sub client_declaration_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  die "client in context $context->{name} is not allowed"
    if exists $context->{upper};

  $exports{"clients-$context->{name}"}=""
    if !exists $files{$context->{name}};
  $files{$context->{name}}++;

  if ($code->match(0,qw(THIS LITT OPER:: WORD WORD:as WORD))) {
    my ($service, $interface, $prefix, $svc)=check_service($code);

    $code->content(1,'kdsClient*',"/*$service*/",'','',$prefix."Client");

    &write_prefix($service, $interface, $prefix, $svc);

    $kdefClient{$prefix}="service:\"$service\", interface:\"".
      $interface."\", &$prefix"."Client";
    $kdefService{$service}->{$interface}=$prefix;

  } else {
    print STDERR  $code->show."\n";
    die "invalid construct with 'client'\n";
  }
  return 1;
}

sub module_initialize {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  die "$tagname in context $context->{upper}->{name} is not allowed"
    if exists $context->{upper}->{upper};
  die "$tagname not allowed in $mode mode"
    if $mode ne "BLOCK";
  if ($code->match(0,qw(THIS SBLK))) {
    $filename=$context->{upper}->{name};
    $filename=~ s/\./_/g;
    $code->content(0,"kStatus $filename\_$context->{upper}->{lineno}_init()");
  }
  Tokens::Initialize::insert("$filename\_$context->{upper}->{lineno}_init()",
			    "kStatus $filename\_$context->{upper}->{lineno}_init();");
}
