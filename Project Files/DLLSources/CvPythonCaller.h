#pragma once

struct Python
{
	struct XML
	{
		static void editorScreenDragOn(int source1, int source2, int dest1, int dest2);
		static void openXMLEditor();
	};

	// Menfolk: city screen: something was dropped on the button of a view; iUnitId: the colonist to place there or -1
	static void cityViewDrop(int iView, int iUnitId);
};
