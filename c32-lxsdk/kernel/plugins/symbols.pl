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
my %export_symbols=();

my @building=();

true;



sub write_back_exports {
  dbmopen %exports, ".exports",0666;
  
  print STDERR "writing exports for $context->{name}\n";
#  print STDERR "symbols in (".(join ",",keys %export_symbols).")\n";
 
  @building=();
  &write_exports_for(\%groups,"");
  
  $exports{"symbols-$context->{name}"}=join ",\n  ",@building;
  $exports{"decls-$context->{name}"}=join "\n",@decls;
  @decls=();
  %groups=();
  %export_symbols=();
  
  close %exports;
}

sub write_exports_for {
  my $gp=shift;
  my $name=shift;
  
#  print STDERR "writing kds://$name: @{$export_symbols->{$name}}\n";
  push @building, @{$export_symbols{$name}} if exists $export_symbols{$name};
  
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
    
#    print STDERR (exists $export_symbols{$group}?"reusing":"flushing")." $group\n";
    $export_symbols{$group}=[] if !exists $export_symbols{$group};
    
    $context->{kdspath}=$group;
    $context->{naked}='yes';
    $context->{hooks}->{export}=['KDSX_SYMBOL', \&symbols_export_hook];
    $context->{hooks}->{objexp}=['KDSX_SYMBOL|(KDS_OBJECT<<8)', \&symbols_export_hook];
      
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
      push @{$export_symbols{$context->{kdspath}}}, "{$tagname, $name, &$cname}";
      $code->content(0,'','');
  } elsif ($mode eq 'INSTR' && $code->match(0,qw(THIS LIST FUNC))) {
      my $name=$code->content(1);
      my $cname=$code->content(2);
      
      push @decls, "void $cname(void);";
      push @{$export_symbols{$context->{kdspath}}}, "{$tagname, $name, $cname}";
      $code->content(0,'','');
  } elsif ($mode eq 'BLOCK' && $code->match(0,qw(THIS LIST FUNC))) {
      my $name=$code->content(1);
      my $cname=$code->content(2);
      $code->content(0,'','');
      
      push @decls,"void $cname(void);";
      push @{$export_symbols{$context->{upper}->{kdspath}}}, "{$tagname, $name, $cname}";
#      print STDERR "$name->$cname registered in $context->{upper}->{kdspath}\n";
#      print STDERR "@{$export_symbols{$context->{upper}->{kdspath}}}\n";
  } else {
      die "invalid construct with 'export' in context $context->{name}: ".$code->show();
  }
  return 1;
}




