
HOME=$PWD
echo "home dir"
echo $HOME
		
	echo "------------------------------------------------"
	echo "Building mkrfs tool..."
	echo "------------------------------------------------"

	if [ ! -f "rfs_3.0.0/lib/iconv/bin/iconv" ] 
	then 
		echo "build iconv~~!!!"
		#######build libiconv-1.13.1
		cd libiconv-1.13.1
		chmod a+x configure
		pwd
		
		mkdir -p $HOME/rfs_3.0.0/lib/iconv
		./configure --prefix=$HOME/rfs_3.0.0/lib/iconv --enable-static --enable-extra-encodings
		make
		make install
	else
		echo "iconv library was already builded!!! Skip to build iconv library....."
	fi

	
	###############
	# mkrfs building
	########
	cd $HOME
	echo $PWD

	if [ ! -f "rfs_3.0.0/mkrfs" ] 
	then 
		echo "Build mkrfs !!!"
		cd rfs_3.0.0
		cp ../../../../../../../system/core/include/private/android_filesystem_config.h .
		make clean
		make		
	else
		echo "MKRFS was already builded!!! Skip to build MKRFS....."
	fi

