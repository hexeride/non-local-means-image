#$patches = @('5','9','13','17','21')
#$threads = @('1','2','4','8','16','32','64','128','256','512','1024')
#$methods = @('s','t','o')

$threads = @('1','2')
$patches = @('5','9')
$methods = @('s','t','o')

$input_image = '0'

foreach ($patch in $patches) {
	foreach ($thread in $threads){
		$results = @()
		$results += $patch
		$results += $thread
		#$results += $method
		
		foreach ($method in $methods) {
			#echo "-p $patch -t $thread -a $method"
			# Run the command and capture its output
			$output = Invoke-Expression ".\NonLocalMeans.exe -h 100 -i $input_image.bmp -o $input_image_$method.bmp -p $patch -t $thread -a $method"
			
			# Initialize an array to hold the results
			
			### Use regex to extract the numbers with "[ft]" unit
			foreach ($line in $output) {
				if ($line -match '(\d*.\d*)\s\[sec\]') {
					$results += $matches[1]
				}
			}
			
			
		}
		# Join the results as CSV line and append to results.csv
		$csvLine = ($results -join ',')
		Add-Content -Path "lastresults.csv" -Value $csvLine
	}
}

