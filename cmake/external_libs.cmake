function(pr_fetch_external_lib IDENTIFIER GIT_URL GIT_SHA)
	get_property(IS_REGISTERED GLOBAL PROPERTY PR_REG_LIB_${IDENTIFIER})
	if(IS_REGISTERED)
		# Don't register library if it has already been registered
		return()
	endif()

	if(NOT PRAGMA_DISABLE_BUILD_FETCH)
		pr_fetch_repository(${IDENTIFIER} ${GIT_URL} ${GIT_SHA} "external_libs/${IDENTIFIER}")
	else()
		add_subdirectory(
			"${CMAKE_SOURCE_DIR}/external_libs/${IDENTIFIER}"
			"${CMAKE_BINARY_DIR}/external_libs/${IDENTIFIER}"
		)
	endif()

	get_property(_sources GLOBAL PROPERTY PR_FLATPAK_SOURCES)
	string(APPEND _sources "
      - type: git
        url: ${GIT_URL}
        commit: ${GIT_SHA}
        dest: 'pragma/external_libs/${IDENTIFIER}'")
	set_property(GLOBAL PROPERTY PR_FLATPAK_SOURCES "${_sources}")

	if(IDENTIFIER MATCHES "util_*")
		set_target_properties(${IDENTIFIER} PROPERTIES FOLDER external_libs/util)
	else()
		set_target_properties(${IDENTIFIER} PROPERTIES FOLDER external_libs)
	endif()
	set_property(GLOBAL PROPERTY PR_REG_LIB_${IDENTIFIER} TRUE)
endfunction()

pr_fetch_external_lib("alsoundsystem"           "https://github.com/Silverlan/alsoundsystem.git"      "b4a1c80e3952f5be8eaa5a60903d366bfd4fafdf")
pr_fetch_external_lib("datasystem"              "https://github.com/Silverlan/datasystem"             "e7c134bdecf8537ce873025ec68d53f4ca7d40ac")
pr_fetch_external_lib("iglfw"                   "https://github.com/Silverlan/iglfw"                  "3440468abcd744a768a960d35b845a29c945e170")
pr_fetch_external_lib("luasystem"               "https://github.com/Silverlan/luasystem"              "a2a64cc780a73bad377750c6873dab6dbfe4584f")
pr_fetch_external_lib("materialsystem"          "https://github.com/Silverlan/materialsystem"         "90e67a063bee942d110eeae92ea175c1595ee0d5")
pr_fetch_external_lib("mathutil"                "https://github.com/Silverlan/mathutil"               "f7efe2a7e15c2e2480c5d5a9f8d267e1ca20d085")
pr_fetch_external_lib("networkmanager"          "https://github.com/Silverlan/networkmanager"         "307e83426280669624ee25f8e3058af96e4e0db3")
pr_fetch_external_lib("oskit"                   "https://github.com/Silverlan/oskit"                  "897e250eff19d640db31535758f8737a306056ac")
pr_fetch_external_lib("panima"                  "https://github.com/Silverlan/panima"                 "78d454726fdd3aca3512fb52844af11fe33f11cf")
pr_fetch_external_lib("prosper"                 "https://github.com/Silverlan/prosper"                "60b48d0397501ceb6ed749b0729e507a1b4e3dbb")
pr_fetch_external_lib("sharedutils"             "https://github.com/Silverlan/sharedutils"            "262b021254460fa2427c783de472d0f19fd080a7")
pr_fetch_external_lib("util_bsp"                "https://github.com/Silverlan/util_bsp"               "6800751473a2fdad8767497283eb69853fec16bd")
pr_fetch_external_lib("util_formatted_text"     "https://github.com/Silverlan/util_formatted_text"    "e52a3c17d4514a33d348d9bddbc8001492462bdc")
pr_fetch_external_lib("util_image"              "https://github.com/Silverlan/util_image"             "3bcf960eab9bd9c0149f18551d1dc4de4d83ac01")
pr_fetch_external_lib("util_pad"                "https://github.com/Silverlan/util_pad"               "9f353dbad247e742a67f87b171dd30810f908b66")
pr_fetch_external_lib("util_pragma_doc"         "https://github.com/Silverlan/util_pragma_doc"        "9a1e2eb2db6fba117ba35d74f4c7ba35f4b6856a")
pr_fetch_external_lib("util_smdmodel"           "https://github.com/Silverlan/util_smdmodel"          "d56004a9920e1477a19d45bdfc76ccfa605caaf0")
pr_fetch_external_lib("util_sound"              "https://github.com/Silverlan/util_sound"             "e1652c5b4bb8a18b9cc545862810959f42f90d13")
pr_fetch_external_lib("util_source2"            "https://github.com/Silverlan/util_source2"           "6afc530201ddeacf7ed1e9d3f25c86969f08e5c9")
pr_fetch_external_lib("util_string"             "https://github.com/Silverlan/util_string"            "ef7bd3436cc9e62e159f858aa30c465bf2d8e882")
pr_fetch_external_lib("util_source_script"      "https://github.com/Silverlan/util_source_script"     "705fb3b9fccc618cf0d816e171f11242bfec933f")
pr_fetch_external_lib("util_timeline_scene"     "https://github.com/Silverlan/util_timeline_scene"    "6092f5ebeef6be95dc9553fe32dd424cc9af92b6")
pr_fetch_external_lib("util_udm"                "https://github.com/Silverlan/util_udm"               "303430ba35aeb182969a5ba97bf0b90ce653f0a9")
pr_fetch_external_lib("util_versioned_archive"  "https://github.com/Silverlan/util_versioned_archive" "0b0e419a112f654c2fdc27e0660309afc4c581b8")
pr_fetch_external_lib("util_vmf"                "https://github.com/Silverlan/util_vmf"               "346aaeb9446349371010423e9a39a31c7cd35afc")
pr_fetch_external_lib("util_zip"                "https://github.com/Silverlan/util_zip"               "308709b8fc505f01c81b782ab9aed2ff6b0dc210")
pr_fetch_external_lib("util_shadergraph"        "https://github.com/Silverlan/util_shadergraph"       "8af4b303223205f906d4cce62cd69cd6cd37a54e")
pr_fetch_external_lib("vfilesystem"             "https://github.com/Silverlan/vfilesystem"            "ff0bd21b66b08dbced8cdde9ca1a31ed11884967")
pr_fetch_external_lib("wgui"                    "https://github.com/Silverlan/wgui"                   "f630a55bfc8a6068fc5859b2ad1307d1bf5da5c0")
pr_fetch_external_lib("util_unicode"            "https://github.com/Silverlan/util_unicode"           "355003f2679e8f80e52026bfd8d3b7e4cb57d982")
pr_fetch_external_lib("cppbezierfit"            "https://github.com/Silverlan/cppbezierfit"           "63dbcaeddba39c80b885fd7eadbbbad560bc1791")
