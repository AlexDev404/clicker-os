# this plug-in adds facilities for writing terminate-on-error code
#
# @noerror(<list of names>);
# each name in the list is the name of a symbol that will be protected
# by the 'noerror' module, that is, definition of objects with that name
# will be protected against initialization failure and will branch towards
# an error control mechanism if needed.

