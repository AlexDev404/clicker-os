# processes import/export statements in module files.

use Tokens::Filter;

print STDERR "using SYMBOL plugin for module\n";

exists $context->{hooks}->{'group'} and 
  die "symbol.pl: keyword 'group' already registered";


$context->{hooks}->{group}=['SYMBOLS.GROUP', \&group_block_hook];

push @{$context->{terminators}},['SYMBOLS.EXPORTS', \&write_back_exports];

# lists the groups
my %groups=();
# lists the groups' contents
my %symbols=();

my @building=();

true;



sub write_back_exports {
  dbmopen %exports, ".exports",0666;
  
  print STDERR "writing exports for $context->{name}\n";
  
  @building=();
  &write_exports_for(\%groups,"");
  
  $exports{"symbols-$context->{name}"}=join ",\n  ",@building;
  
  %groups=();
  %symbols=();
  
  close %exports;
}

sub write_exports_for {
  my $gp=shift;
  my $name=shift;
  
  print STDERR "writing kds://$name using $gp\n";

  push @building, @{$symbols->{$name}} if exists $symbols->{$name};
  
  print STDERR "processing ".(keys %{$gp})." sub sets of kds://$name\n";
  foreach (keys %{$gp}) {
    push @building,"{KDSX_GROUP,\"$_\",NULL}";
    &write_exports_for($gp->{$_}, ($name?"$name.$_":$_));
    push @building,"{KDSX_ENDGROUP,NULL,NULL}";
  }
}


# we saw a 'group "<service>" { ... } block.
# reminder: as this is a BLOCK mode, it'll be evaluated in the new context.
# we can't do much things by now but recording that we have another server
# in the current file for a given service.
sub group_block_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $mode eq 'BLOCK' or die "unexpected 'server' in mode '$mode'";

  if ($code->match(0,qw(THIS LITT SBLK))) {
    my $group=$code->content(1);
    $group =~ s/"(.*)"/$1/;
    $group = $context->{upper}->{kdspath}.".".$group if exists $context->{upper}->{kdspath};
    
    my @pt = split /\./, $group;
    my $where = \%groups;
    
    foreach (@pt) {
       $where->{$_} = {} if !exists $where->{$_};
       $where=$where->{$_};
    }
    
    $symbols{$group}=[] if !exists $symbols{$group};
    
    $context->{kdspath}=$path;
    $context->{naked}='yes';
    $context->{hooks}->{export}=['SYMBOLS.EXPORT', \&symbols_export_hook];

      
    $context->{naked}='yes';
    $code->content(0,'','');
  } else {
    die "invalid construct with 'group'".$code->show;
  }
}

# 'export' ("kdsname") name [= ... ];
# 'export' ("kdsname") func(...);
# 'export' ("kdsname") func(...) { ... }


sub symbols_export_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  if ($mode eq 'INSTR' && $code->match(0,qw(THIS LIST WORD))) {
   
      my $name=$code->content(1);
      my $cname=$code->content(2);
      
      push @decls, "extern void* $cname;";
      push @{$symbols{$context->{kdspath}}}, "{KDSX_SYMBOL, $name, &$cname}";
      $code->content(0,'','');
  } elsif ($mode eq 'INSTR' && $code->match(0,qw(THIS LIST FUNC))) {
      my $name=$code->content(1);
      my $cname=$code->content(2);
      
      push @decls, "void $cname(void);";
      push @{$symbols{$context->{kdspath}}}, "{KDSX_SYMBOL, $name, $cname}";
      $code->content(0,'','');
  } elsif ($mode eq 'BLOCK' && $code->match(0,qw(THIS LIST FUNC))) {
      my $name=$code->content(1);
      my $cname=$code->content(2);
      $code->content(0,'','');
      
      push @decls,"void $cname(void);";
      push @{$symbols{$context->{kdspath}}}, "{KDSX_SYMBOL, $name, $cname}";
  } else {
      die "invalid construct with 'export' in context $context->{name}: ".$code->show();
  }
}


# we have 'method <name>(
sub method_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  if ($mode eq 'BLOCK') {
    die "'method' not allowed out of 'implements' block"
      if !exists $context->{upper}->{interface};

    my $prefix=$context->{upper}->{prefix};

    $prefix or die "no prefix in $context->{upper}->{name}";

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




