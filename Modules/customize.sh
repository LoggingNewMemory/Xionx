LATESTARTSERVICE=true

ui_print "------------------------------------"
ui_print "                Xionx               "
ui_print "------------------------------------"
ui_print "        By: Kana Wesley Yamada      "
ui_print "------------------------------------"
ui_print " "

ui_print "------------------------------------"
ui_print "            MODULE INFO             "
ui_print "------------------------------------"
ui_print "Name : Xionx"
ui_print "Version : 5.0"
ui_print " "

ui_print "          Installing Xionx         "
ui_print " "

unzip -o "$ZIPFILE" 'MainExec/*' -d $MODPATH >&2
set_perm_recursive $MODPATH/MainExec 0 0 0755 0755