# support for 'kres' programming interface. 
# last debug: 2006.01.15: explicit structure for kresClass initialization.


use Tokens::Filter;
use Tokens::Context;
use Tokens::Initialize;
use Tokens::Onerror;

my $QUIET=main::quiet('resource.pl');
my $ctx=new Tokens::Context('RESOURCE');

my $export_file_name=".exports";
$export_file_name=$ENV{CMSYMBOLS_EXPORT_FILE}
  if exists $ENV{CMSYMBOLS_EXPORT_FILE};

$ctx->sethook(\&resource_block_hook,'@resource');
$ctx->wrinit(0,"#include <api/kernel.api>","#include <sys/global.h>",
	     "#ifndef __SYMBOLS_PROVIDES_PROCESS","#include <api/process.sym>","#endif",
	     "#include <syscall.h>","#include <sys/resource.h>",
	    "#include <sys/kalloc.h>");
my ($FailReturnTarget,$FailReturnSetup,$FailReturnCleanup)=Tokens::Onerror::import();

$ctx->terminator(\&write_back_inits);
$QUIET or print STDERR "[resource] ready for operations\n";

return true;

sub write_back_inits {
  my @inits=Tokens::Initialize::listall();
  $QUIET or print STDERR "[resource] writing inits for $context->{name} (@inits)\n";

  if (@inits) {
    
    dbmopen %exports, $export_file_name, 0600;

    $exports{"init-$context->{name}"}=join '@@@', @inits;
    $exports{"init-decl-$context->{name}"}=join '@@@', 
      Tokens::Initialize::listall_decls();
    dbmclose %exports;
  }
}

# the resource block, consisting of @resource <type> as 'PNAME' { ... }
# within this block, we allow 'create', 'destroy', 'private' and 'public'.
sub resource_block_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  ($mode eq 'BLOCK' && $code->match(0,qw(THIS WORD WORD:as LITT SBLK)))
    or die "invalid syntax for '\@resource' in ".$code->show;

  $context->{resource_name}=$code->content(1);
  $context->{resource_shortname}=$code->content(3);

  $ctx->sethook(\&resource_private_block,'private');
  $ctx->sethook(\&resource_ctor,'create');
  $ctx->sethook(\&resource_dtor,'destroy');
  $ctx->sethook(\&resource_method,'method');

  $context->{naked} = 'resource';
  $code->content(0,'','','','');

# this is no longer needed : we have automatic init() of the class at module init time.
#  push @{$context->{init}}, 
#    "#define $context->{resource_name}_init() ".
#      "kresClassRegister($context->{resource_shortname}, &__kr_$context->{resource_name}_class)";
  $QUIET or print STDERR "entered [resource] mode on $code\n";
  
  $context->{whendone} = \&write_resource_structure;

}

# process the 'private' block which defines instance variables.
# we'll use __kr_<name>_private as name.
sub resource_private_block {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  my $resource=$context->{upper};
  ($mode eq 'BLOCK' && $code->match(0,qw(THIS SBLK)))
    or die "invalid syntax for \@resource:private";
  exists $resource->{resource_name} or die "no resource for private block ??";
  $resource->{resource_private}="struct __kr_$resource->{resource_name}_private";
  $code->content(0,$resource->{resource_private});
  $context->{default}=\&process_all_instances;
}

sub process_all_instances {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  
  if ($code->scan(qw(WORD EOI))) {
    my $sym=$code->content(0);
    $context->{upper}->{hooks}->{$sym}=
      ["this->$sym",\&rewrite_symbol];
    $QUIET or print STDERR "\n\@_@ no watching $sym\n";
  } else {
    $QUIET or print STDERR "dunno what to do with ".$code->show."\n";
  }

}

# everytime a 'watched' symbol is met, we replace it.
sub rewrite_symbol {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  return 1 if $code->match(1,qw(OPER:. THIS));
  return 1 if $code->match(1,qw(OPER:-> THIS));
  
  $code->match(0,qw(THIS)) or die "doh !?";
  $QUIET or print STDERR "rewriting $tagname\n";
  $code->content(0,$tagname);
  return 1;
}

# just ensure that <param>.length is translated as appropriate.
sub user_param_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  return 1 if !$code->match(0,qw(THIS OPER:. WORD:length));
  $code->content(0,$tagname,'','');
  return 1;
}

my $method_context;

#perform method rewriting rules. This include 
sub resource_method {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  my $resource=$context->{upper};

  ($mode eq 'BLOCK' && $code->match(0,qw(THIS FUNC LIST SBLK)))
    or die "invalid syntax for \@resource:method";

  my $args=$code->subset(2);
  my $mth= $code->content(1);
  $ctx->wrfini(0,"return __kr_retval;");
  my ($inregs,$outregs) = &scan_args($args,1,1);
  $code->content(0,"int"," __kr_$resource->{resource_name}__$mth",
		 "(kResource* __resource, kresParams* __params)");
  $ctx->wrinit(0,"struct __kr_$resource->{resource_name}_private* this=",
	       "__resource->descr;",
	      "int __kr_retval=0;");
  $ctx->wrfini(0,"(void) this;\n__kr_end_method:");
  $ctx->sethook(\&return_hook,"return");
  $QUIET or print STDERR "hook for return activated.\n";
  push @{$resource->{resource_methods}}," __kr_$resource->{resource_name}__$mth";
    
}


# rewrite a call to "return" in a method.
sub return_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $QUIET or print STDERR "$tagname($mode): ".$code->show()."\n";

  $code->content(0,"{__kr_retval=")
    if $code->match(0,qw(THIS));
  if ($code->scan(qw(EOI))) {
    $code->content(0,"; goto __kr_end_method;}");
    $QUIET or print STDERR "translated: ".$code->show()."\n";
  } else {
    die "failed to scan for EOI in ".$code->show;
  }
}

sub terminate_resource_ctor {
  my $state=Tokens::Onerror::getstate();
  $QUIET or print STDERR "[resource.pl] onerror state is $state at end of resource ctor.\n";
  if ($state eq 'requested') {
    $ctx->wrinit(0,$FailReturnSetup);
    $ctx->wrfini(0,$FailReturnCleanup);
    $ctx->wrfini(0,$FailReturnTarget.":{",
		 &Tokens::Onerror::listall(),
		 "return NULL;","}");
    $QUIET or print "'onerror' data written down for resource ctor.\n";

  } else {
    print STDERR "resource ctor's onerror data already written (or useless).\n";
  }
  
  $ctx->wrfini(0,"}", "__resource->state=KRES_USED; __resource->descr=this;",
	       "return this;")
    if defined $context->{upper}->{resource_private};
}

# called for @resource:create() function's block. 
# prepare the resource object, setup aliases for private members
# and write code to access user-passed arguments.
sub resource_ctor {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  my $resource=$context->{upper};

  ($mode eq 'BLOCK' && $code->match(0,qw(THIS LIST SBLK)))
    or die "invalid syntax for \@resource:create";

  # enter arguments list.
  my $args=$code->subset(1);
  my $private=$resource->{resource_private};

  if (defined $private) {
    $ctx->wrinit(0,"$private *this=kalloc(KMEM_USER,sizeof($private));");
    $ctx->write(0,"if (!this) return NULL;"," else {","\n");
#    $ctx->wrfini(0,"}", "__resource->state=KRES_USED; __resource->descr=this;","return this;");
  }


  my ($inregs,$outregs) = &scan_args($args,2,1);
  
  $code->content(0,"kresDescriptor* __kr_$resource->{resource_name}_create",
		 "(kResource* __resource, kresParams* __params)");
  $ctx->disable('create','destroy','private','method');
  $resource->{resource_ctor}='yes';

  &Tokens::Onerror::insert('/* resource.pl cleanup */','if (this) kfree(this);');
  $context->{whendone}=\&terminate_resource_ctor;
  $context->{error_returntype}="kresDescriptor*";
  Tokens::Onerror::write_errval($ctx,0,"(kresDescriptor*)0");

}

sub resource_dtor {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  my $resource=$context->{upper};

  ($mode eq 'BLOCK' && $code->match(0,qw(THIS LIST SBLK)))
    or die "invalid syntax for \@resource:create";
  $code->content(0,"kStatus"," __kr_$resource->{resource_name}_destroy",
		 "(struct kResource* __resource)");
  $ctx->wrinit(0,"struct __kr_$resource->{resource_name}_private* this=",
	       "__resource->descr;");
  $ctx->wrfini(0,"kfree(this);",
	       "return SUCCESS;");
  $ctx->disable('create','destroy','private','method');
  $resource->{resource_dtor}='yes';
}



sub write_resource_structure {
  my $resource=$context;
  my $mthcount=(1+$#{$context->{resource_methods}});
  $ctx->write(0,"struct {struct kresClass _h; kresMethod* _m[$mthcount];} ".
	      "__kr_$context->{resource_name}_class = {_h:{",
	      "id: $context->{resource_shortname},",
	      "nbMethods:$mthcount,",
	      exists $context->{resource_ctor}?"__kr_$context->{resource_name}_create,":"",
	      exists $context->{resource_dtor}?"__kr_$context->{resource_name}_destroy,":"",
	      "}, _m:{",
	      join ',',@{$context->{resource_methods}},
	      "}",
	      "};"
	     );

  $ctx->write(0,"kStatus __kr_$context->{resource_name}_classinit() {",
	      "   return kresClassRegister($context->{resource_shortname},",
	      "                            &(__kr_$context->{resource_name}_class._h));",
	      "}"
	     );
  Tokens::Initialize::insert("__kr_$context->{resource_name}_classinit()",
			     "kStatus __kr_$context->{resource_name}_classinit();");
  $QUIET or print STDERR "[resource] $context->{resource_name} initializer pushed for later use\n";
}


sub scan_args {
  my $args=shift;
  my $inregs=shift;
  my $outregs=shift;

  # process all the arguments. If '@user' magic word is found, insert
  # an extra argument for passing it. Perform registers allocation and stuff.

    return if $args->isempty();
    
  do {
      $QUIET or print STDERR $args->show."\n";
    if ($args->match(0,qw(FUNC:@user LIST WORD))) {
      #we have a user-passed argument. call userAddress() to retrieve its
      #value if needed.
      my $basetype=$args->content(1);

      die "not enough registers to assume parameters list" if $inregs>4;
      $basetype=~s/\((.*)\)/$1/;
      $ctx->wrinit(0,"$basetype ".$args->content(2).
		   "=userAddress(0,KPARAM$inregs(__params),KPARAM".
		   ($inregs+1)."(__params),0);");
      $ctx->setxhook($args->content(2),"KPARAM".($inregs+1)."(__params)",\&user_param_hook);

      $inregs+=2;


    } elsif ($args->match(0,qw(FUNC:@uout LIST WORD))) {
      my $basetype=$args->content(1);

      die "not enough registers to assume parameters list" if $outregs>4;
      $basetype=~s/\((.*)\)/$1/;
      $ctx->wrfini(0,"$basetype ".$args->content(2).
		   "=userAddress(0,KPARAM$outregs(__params),KPARAM".
		   ($outregs+1)."(__params),0);");
      $inregs+=2;

    } elsif ($args->match(0,qw(WORD:@out WORD WORD))) {
      # we have an atomic argument ... 
      die "not enough registers to assume parameters list" if $outregs>5;
	$basetype=$args->content(1);
	$varname=$args->content(2);
	$QUIET or print STDERR "output argument $varname\n";
	$ctx->wrinit(0,"$basetype $varname;");
	$ctx->wrfini(0,"KPARAM$outregs(__params)=$varname;\n");
	$outregs++;
    } elsif ($args->match(0,qw(WORD WORD))) {
      # we have an atomic argument ... 
      die "not enough registers to assume parameters list" if $inregs>5;
	
      $ctx->wrinit(0,$args->content(0)." ".$args->content(1).
		   "=KPARAM$inregs(__params);\n");
      push @defs, $args->content(0)." ".$args->content(1);
      $inregs++;
      # just in case an argument covers a private or something else ;>
      $ctx->disable($args->content(1));
    } else {
      die "cannot understand argument in ".$args->show();
    }
  } while ($args->scan(qw(LSEP)));
  return ($inregs, $outregs);
}
