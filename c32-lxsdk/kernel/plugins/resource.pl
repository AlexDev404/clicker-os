use Tokens::Filter;
use Tokens::Context;


$ENV{C32QUIET} or print STDERR "[resource.pl]";
$QUIET=exists $ENV{C32QUIET}?$ENV{C32QUIET}:1;

my $ctx=new Tokens::Context('RESOURCE');

$ctx->sethook(\&resource_block_hook,'@resource');
$ctx->wrinit(0,"#include <sys/global.h>",
	     "#include <syscall.h>","#include <sys/resource.h>");


return true;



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

  push @{$context->{init}}, 
    "#define $context->{resource_name}_init() ".
      "kresClassRegister($context->{resource_shortname}, &__kr_$context->{resource_name}_class)";
  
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
    print STDERR "\n\@_@ no watching $sym\n";
  } else {
    print STDERR "dunno what to do with ".$code->show."\n";
  }

}

# initially sub moclass_ctor_params {
sub rewrite_symbol {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  return 1 if $code->match(1,qw(OPER:. THIS));
  return 1 if $code->match(1,qw(OPER:-> THIS));
  
  $code->match(0,qw(THIS)) or die "doh !?";
  print STDERR "rewriting $tagname\n";
  $code->content(0,$tagname);
  return 1;
}

sub resource_method {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  my $resource=$context->{upper};

  ($mode eq 'BLOCK' && $code->match(0,qw(THIS FUNC LIST SBLK)))
    or die "invalid syntax for \@resource:method";

  my $args=$code->subset(2);
  my $mth= $code->content(1);
  my ($inregs,$outregs) = &scan_args($args);
  $code->content(0,"int __kr_$resource->{resource_name}__",
		 "(kResource* __resource, kresParams* __params)");
}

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
    $ctx->wrfini(0,"}","return this;");
  }


  my ($inregs,$outregs) = &scan_args($args);
  
  $code->content(0,"kresDescriptor* __kr_$resource->{resource_name}_create",
		 "(kResource* __resource, kresParams* __params)");
  $ctx->disable('create','destroy','private','method');

}

sub resource_dtor {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  my $resource=$context->{upper};

  ($mode eq 'BLOCK' && $code->match(0,qw(THIS LIST SBLK)))
    or die "invalid syntax for \@resource:create";
  $code->content(0,"kStatus __kr_$resource->{resource_name}_destroy",
		 "(struct kResource* __resource)");
  $ctx->wrinit(0,"struct __kr_$resource->{resource_name}_private* this=",
	       "__resource->descr;");
  $ctx->wrfini(0,"return SUCCESS;");
  $ctx->disable('create','destroy','private','method');
}



sub write_resource_structure {

}


sub scan_args {
  my $args=shift;
  my $inregs=1;
  my $outregs=1;

  # process all the arguments. If '@user' magic word is found, insert
  # an extra argument for passing it. Perform registers allocation and stuff.

  do {
    if ($args->match(0,qw(FUNC:@user LIST WORD))) {
      #we have a user-passed argument. call userAddress() to retrieve its
      #value if needed.
      my $basetype=$args->content(1);

      die "not enough registers to assume parameters list" if $inregs>4;
      $basetype=~s/\((.*)\)/$1/;
      $ctx->wrinit(0,"$basetype ".$args->content(2).
		   "=userAddress(0,KPARAM$inregs(__params),KPARAM".
		   ($inregs+1)."(__params),0);");
      $inregs+=2;
    } elsif ($args->match(0,qw(FUNC:@uout LIST WORD))) {
      my $basetype=$args->content(1);

      die "not enough registers to assume parameters list" if $outregs>4;
      $basetype=~s/\((.*)\)/$1/;
      $ctx->wrfini(0,"$basetype ".$args->content(2).
		   "=userAddress(0,KPARAM$outregs(__params),KPARAM".
		   ($outregs+1)."(__params),0);");
      $inregs+=2;
    } elsif ($args->match(0,qw(WORD:@out WORD))) {
      # we have an atomic argument ... 
      die "not enough registers to assume parameters list" if $outregs>5;

      $ctx->wrfini(0,$args->content(0)." ".$args->content(1).
		   "=KPARAM$outregs(__params);\n");
      push @defs, $args->content(0)." ".$args->content(1);
      $outregs++;
    } elsif ($args->match(0,qw(WORD WORD))) {
      # we have an atomic argument ... 
      die "not enough registers to assume parameters list" if $inregs>5;

      $ctx->wrinit(0,$args->content(0)." ".$args->content(1).
		   "=KPARAM$inregs(__params);\n");
      push @defs, $args->content(0)." ".$args->content(1);
      $inregs++;
      # just in case an argument covers a private or something else ;>
      $ctx->discard($args->content(2));
    } else {
      die "cannot understand argument in ".$args->show();
    }
  } while ($args->scan(0,qw(LSEP)));
  return ($inregs, $outregs);
}
