static float calcAVG(float arr[], int size) {
	if(size <= 0) { return 0;}
	float ret = 0;
	float smallest = arr[0];
	float biggest = arr[0];
	for (int i = 0; i < size; i++) {
		ret += arr[i];
		if (smallest > arr[i]) {
			smallest = arr[i];
		}
		if (biggest < arr[i]) {
			biggest = arr[i];
		}
	}
	if(size > 2) {
		ret -= smallest;
		ret -= biggest;
		ret = ret / (size - 2);
	} else {
		ret = ret / size;
	}
	return ret;

}
