# this is the plug-in for lists.

# list(<base type>) <comma-separated names>
#    declare names in the current block as being pointers to lists of 
#    base type.

# cdr <list> 
#    invokes lCdr(<list>)
#
# car <list>
#    invokes lCar(<base type>, <list>)

# foreach <var> (<list>) { <instr> }
#    sweeps the list, using 'var' as a <listType> value that will 
#    receive successive values.

use Tokens::Filter;

print STDERR "using LIST plugin for $context->{name}\n";

exists $context->{hooks}->{list} and die "'list' is already a keyword (".$context->{hooks}->{list}->[0];

$context->{hooks}->{list}=['LIST.DECL', \&list_declaration_hook];
push @{$context->{init}},"#include <koLib/list.h>\n";

if (exists $context->{hooks}->{foreach}) {
  print STDERR "hooking FOREACH definition from ".$context->{hooks}->{foreach}->[0];
  $foreach_hook=$context->{hooks}->{foreach}->[1];
} else {
  $foreach_hook=sub {
    my $code=new Tokens::Filter((@_)[2,3]);
    die "invalid construct".$code->show;
  };
}
$context->{hooks}->{foreach}=['LIST.FOREACH', \&list_foreach_hook];

true;

#------------------------------------------------------
# we saw a 'foreach <var> (<list>) { ... }' construct.
# note that empty-body 'foreach' loops are not allowed.
sub list_foreach_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  print STDERR "rewriting $tagname in $mode context ...\n";

  die "cannot use $tagname in $mode mode" if $mode ne 'BLOCK';

  if ($code->match(0,qw(THIS WORD LIST))) {
    my $varname=$code->content(1);
    my $listname=$code->content(2);

    exists $context->{hooks}->{$listname} or die "$listname has unknown type";
    my $listtype=$context->{hooks}->{$listname}->[0];

    push @{$context->{init}},
      ("koList* __kolistptr;",
       "for (__kolistptr=$listname;__kolistptr;__kolistptr=lCdr(__kolistptr)) {",
       "   $listtype $varname=lCar($listtype,__kolistptr);");
    push @{$context->{cleanup}},"}";
    $context->{name}="";
  } else {
    $foreach_hook(@_);
  }
  return 1;
}

#-------------------------------------------------------------------
# this function gets called when the "list" token is seen somewhere.
# it will try to declare what follows as a list pointer.
sub list_declaration_hook
{
    my ($mode, $tagname)=@_;
    my $code=new Tokens::Filter((@_)[2,3]);

    print STDERR $code->show;
    print STDERR "rewriting $tagname in $mode context ...\n";

    if ($code->match (0,qw(THIS:list LIST WORD))) {
	my $type=$code->content(1);
	$context->{hooks}->{$code->content(2)}=[$type, \&list_use_hook];

	$code->content(0,'koList *');
	$code->content(1,'');
	
	if ($mode eq 'INSTR') {	
	    while($code->scan(qw(LSEP:, WORD))) {
		$context->{hooks}->{$code->content(1)}=[$type, \&list_use_hook];
		$code->content(1,"* ".$code->content(1));
	    }
	}
    } elsif ($code->match (0,qw(THIS:list LIST FUNC))) {
	$context->{fct_retval}='koList*';
	$context->{fct_retval_listtype}=$code->content(1);
	$code->content(0,'koList *');
	$code->content(1,'');	
    } else {
	die "invalid construct list($type) $name->{type}";
    }

    print STDERR "done: ". $code->show ."\n";
    return 1;
}

# this function gets called when a list pointer is seen somewhere.
sub list_use_hook
{
    print STDERR "processing [ @_ ]\n";

    my ($mode, $tagname)=@_;
    my $code=new Tokens::Filter((@_)[2,3]);

    print STDERR "rewriting list($tagname) in $mode context ...\n";
    print STDERR $code->show."\n";

    if ($code->match(1,qw(WORD:cdr THIS))) {
	$code->content(1,"lCdr(".$code->toString.")");
    } elsif ($code->match(1,qw(WORD:car THIS))) {
	$code->content(1,"lCar($tagname,".$code->toString.")");
    }

    print STDERR "done: ".$code->show;

}

