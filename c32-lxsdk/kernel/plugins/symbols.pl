# processes import/export statements in module files.

use Tokens::Filter;
use Tokens::Context;

$ENV{C32QUIET} or print STDERR "[symbol.pl]";
$QUIET=exists $ENV{C32QUIET}?$ENV{C32QUIET}:1;

my $ctx=new Tokens::Context('symbols');
$ctx->sethook(\&group_block_hook,'group');
$ctx->sethook(\&symbols_hook,'symbols');
$ctx->sethook(\&nosymbols_hook,'nosymbols');
$ctx->terminator(\&write_back_exports);

# lists the groups
my %groups=();
# lists the groups' contents
my %export_symbols=();

my @building=();

my $export_file_name=".exports";
$export_file_name=$ENV{CMSYMBOLS_EXPORT_FILE}
  if exists $ENV{CMSYMBOLS_EXPORT_FILE};

true;



sub write_back_exports {
  dbmopen %exports, $export_file_name ,0600;
  $QUIET or print STDERR "writing exports for $context->{name}\n";

  # write the name of the ".sym" file in the %exports
  if (exists $context->{symbols_filename}) {
    !$exports{__target_filename} 
      or $exports{__target_filename} eq $context->{symbols_filename}
	or die ".exports is already bound to $exports{__target_filename}, cannot rebind to $context->{symbols_filename}";
    $exports{__target_filename}=$context->{symbols_filename}
  }



  @building=();
  &write_exports_for(\%groups,"");

  # write back symbol list and declaration list contributions
  $exports{"symbols-$context->{name}"}=join ",\n  ",@building;
  my $ifname="\U$context->{name}\E";
  $ifname=~ s/\.C/_H/;
  $exports{"decls-$context->{name}"}="\n".
    "#ifndef __$ifname\n".join("\n",@decls).
      "\n#endif";
  @decls=();
  %groups=();
  %export_symbols=();

  close %exports;
}

sub write_exports_for {
  my $gp=shift;
  my $name=shift;

  push @building, @{$export_symbols{$name}} if exists $export_symbols{$name};

  $QUIET or print STDERR "processing ".(keys %{$gp}).
    " sub sets of kds://$name\n";
  foreach (keys %{$gp}) {
    push @building,"{KDSX_GROUP,\"$_\",NULL}";
    &write_exports_for($gp->{$_}, ($name?"$name.$_":$_));
    push @building,"{KDSX_ENDGROUP,NULL,NULL}";
  }
}


# we're using '@symbols "<file>"' to give a file towards which
# exported symbols should go. The real file will usually be in
# <api/file.sym>

sub symbols_hook {
  my ($mode,$tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $mode eq 'INSTR' or die "unexpected 'symbols' in mode '$mode'";

  if ($code->match(0,qw(THIS LITT EOI))) {
    my $filename=$code->content(1);
    $filename =~ s/"(.*)"/$1/;
    push @{$context->{init}}, "#define __SYMBOLS_PROVIDES_\U$filename\E\n";
    
    $context->{symbols_filename}=$filename;
    $code->content(0,'','');
    return 0;
  } else {
    die "inproper use of 'symbols': ".$code->show;
  }
}

# prevent symbols from a given module to be included.
sub nosymbols_hook {
  my ($mode,$tagname)=@_;
  my $code = new Tokens::Filter((@_)[2,3]);
  
  $mode eq 'INSTR' or die "unexpected 'nosymbols' in mode '$mode'";
  if ($code->match(0,qw(THIS LITT EOI))) {
    my $filename=$code->content(1);
    $filename =~ s/"(.*)"/$1/;
    push @{$context->{init}}, "#define __SYMBOLS_PROVIDES_\U$filename\E\n";
    $code->content(0,'','');
    return 0;
  } else {
    die "improper use of 'nosymbols': ".$code->show;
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

    $export_symbols{$group}=[] if !exists $export_symbols{$group};

    $context->{kdspath}=$group;
    $context->{naked}='yes';
    $context->{name}="group $group";
    
    $ctx->setxhook('public','KDSX_SYMBOL', \&symbols_public_hook);
    $ctx->setxhook('import','KDSX_IMPORT', \&symbols_export_hook);
    $ctx->setxhook('export','KDSX_SYMBOL', \&symbols_export_hook);
    $ctx->setxhook('objexp','KDSX_SYMBOL|(KDS_OBJECT<<8)', \&symbols_export_hook);
      
    $code->content(0,'','','');
  } else {
    die "invalid construct with 'group'".$code->show;
  }
}

# 'public' works the same way as 'export', but it assumes the name 
# of the C var/function will be the name for the current group.
sub symbols_public_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  if ($mode eq 'INSTR' && $code->match(0,qw(THIS WORD))) {
    # this is actually an atomic variable export
    my $name=$code->content(1);

    push @decls, "extern void* $name;";
    push @{$export_symbols{$context->{kdspath}}}, 
      "{$tagname, \"$name\", &$name}";
    $code->content(0,'');
  }
  elsif ($mode eq 'INSTR' && $code->match(0,qw(THIS FUNC))) {
    # this is a function prototype export
    my $name=$code->content(1);

    push @decls, "void $name(void);";
    push @{$export_symbols{$context->{kdspath}}}, 
      "{$tagname, \"$name\", $name}";
    $code->content(0,'');
  }
  elsif ($mode eq 'BLOCK' && $code->match(0,qw(THIS FUNC))) {
    # this is a function body export
    my $name=$code->content(1);
    $code->content(0,'');

    push @decls,"void $name(void);";
    push @{$export_symbols{$context->{upper}->{kdspath}}}, 
      "{$tagname, \"$name\", $name}";

  } elsif ($mode eq 'BLOCK' && $code->match(0,qw(THIS WORD OPER:=))) {
    # and this is a structured variable export with a value

    my $name=$code->content(1);
    $code->content(0,'');

    push @decls, "extern void* $name;";
    push @{$export_symbols{$context->{kdspath}}}, 
      "{$tagname, \"$name\", &$name}";
  } else {
      die "invalid construct with 'public' in context $context->{name}: ".$code->show();
  }
  return 1;
}


# 'export' ("kdsname") name [= ... ];
# 'export' ("kdsname") func(...);
# 'export' ("kdsname") func(...) { ... }


sub symbols_export_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  if ($mode eq 'INSTR' && $code->match(0,qw(THIS LIST WORD))) {
    # this is actually an atomic variable export
    my $name=$code->content(1);
    my $cname=$code->content(2);

    push @decls, "extern void* $cname;";
    die "cannot use symbol import/export out of 'group' block': ".$code->show()
      if !exists $context->{kdspath};
    push @{$export_symbols{$context->{kdspath}}}, 
      "{$tagname, $name, &$cname}";
    $code->content(0,'','');
  }
  elsif ($mode eq 'INSTR' && $code->match(0,qw(THIS LIST FUNC))) {
    # this is a function prototype export
    my $name=$code->content(1);
    my $cname=$code->content(2);

    push @decls, "void $cname(void);";
    die "cannot use symbol import/export out of 'group' block': ".$code->show()
      if !exists $context->{kdspath};
    push @{$export_symbols{$context->{kdspath}}}, 
      "{$tagname, $name, $cname}";
    $code->content(0,'','');
  }
  elsif ($mode eq 'BLOCK' && $code->match(0,qw(THIS LIST FUNC))) {
    # this is a function body export
    # in BLOCK mode, the kdspath is in the enclosing block.
    my $name=$code->content(1);
    my $cname=$code->content(2);
    $code->content(0,'','');

    push @decls,"void $cname(void);";
    die "cannot use symbol import/export out of 'group' block': ".$code->show()
      if !exists $context->{upper}->{kdspath};

    push @{$export_symbols{$context->{upper}->{kdspath}}}, 
      "{$tagname, $name, $cname}";

  } elsif ($mode eq 'BLOCK' && $code->match(0,qw(THIS LIST WORD OPER))) {
    # and this is a structured variable export with a value

    my $name=$code->content(1);
    my $cname=$code->content(2);
    $code->content(0,'','');

    push @decls, "extern void* $cname;";
    die "cannot use symbol import/export out of 'group' block': ".$code->show()
      if !exists $context->{upper}->{kdspath};
    push @{$export_symbols{$context->{upper}->{kdspath}}}, 
      "{$tagname, $name, &$cname}";
  } else {
      die "invalid construct with 'export' in context $context->{name}: ".$code->show();
  }
  return 1;
}




