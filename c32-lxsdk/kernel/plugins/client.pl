# @using <api file> { 
#   kds.service.name = prefix;
#   kds.service.* = prefix;
# }

# informations about the services, interfaces and methods are stored in
# a dbm file built from the .IDL files ...

use Tokens::Filter;

print STDERR "using CLIENT plugin for module\n";

dbmopen %kdsidl,"$ENV{CLICKER}/.kdsidl",0444 or 
  die "cannot access kds/idl binary database";

dbmopen %exports,".exports",0666 or 
  die "cannot access/create exports binary database";

exists $context->{hooks}->{'@using'} and 
  die "client.pl: keyword '\@using' already registered";

exists $context->{hooks}->{client} and
  die "client.pl: keyword 'client' already registered";

$context->{hooks}->{client}=['CLIENT.DECL', \&client_declaration_hook];
$context->{hooks}->{'@using'}=['CLIENT.USING', \&client_using_hook];

%files=();
%clients=();

true;


# we saw a 'client (<service>):<interface> = prefix;'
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

    if (! ($context->{kds_api}=~ /$apiname/) ) {
      $context->{kds_api}.=$apiname;
      $code->content(0,"#include $apiname\n");
      # push @{$context->{init}}, "#include $apiname\n";
    } else {
      $code->content(0,"");
    }


    $code->content(1,'kdsClient*');
    $code->content(2,"/*$service*/");
    $code->content(4,'');
    $code->content(5,$prefix."Client");

    while ($interface) {
      unshift @{$context->{init}},"#define __\U$svc\E".
	"_\U$interface\E_PREFIX(x) $prefix##x\n";
      $interface=$kdsidl{"base-$service:$interface"};
    }

    $exports{"clients-$context->{name}"}.=$prefix."Client,";
    $exports{files}=$exports{files}.$context->{name}.","
      if !($exports{files}=~/$context->{name}/);

    $exports{"client-$prefix"}=
      "{ service:\"$service\", interface:\"".
	$code->content(3)."\", &$prefix"."Client, {NULL}}";

    $code->content(3,'');
  } else {
    print STDERR  $code->show."\n";
    die "invalid construct with 'client'\n";
  }
}
