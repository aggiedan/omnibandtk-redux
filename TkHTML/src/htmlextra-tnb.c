#include <tk.h>
#include "htmlwidget.h"

/* Hack -- Force the display info up-to-date */
/* See HtmlRedrawCallback() */
void HtmlUpdateDisplayInfo(HtmlWidget *htmlPtr)
{
	Tk_Window tkwin = htmlPtr->tkwin;
	int redoSelection = 0;

	/* Make sure the layout info is up-to-date */
	if ((htmlPtr->flags & RESIZE_ELEMENTS) != 0 &&
		(htmlPtr->flags & STYLER_RUNNING) == 0)
	{
		HtmlImage *pImage;
		for (pImage = htmlPtr->imageList; pImage; pImage = pImage->pNext)
		{
			pImage->pList = 0;
		}
		htmlPtr->lastSized = 0;
		htmlPtr->flags &= ~RESIZE_ELEMENTS;
		htmlPtr->flags |= RELAYOUT;
	}

	if ((htmlPtr->flags & (RELAYOUT | EXTEND_LAYOUT)) != 0 &&
		(htmlPtr->flags & STYLER_RUNNING) == 0)
	{
		htmlPtr->nextPlaced = 0;
		htmlPtr->nInput = 0;
		htmlPtr->varId = 0;
		htmlPtr->maxX = 0;
		htmlPtr->maxY = 0;
#if 0
		ResetLayoutContext(htmlPtr);
#endif
		htmlPtr->firstBlock = 0;
		htmlPtr->lastBlock = 0;
		redoSelection = 1;
		htmlPtr->flags &= ~RELAYOUT;
		htmlPtr->flags |= HSCROLL | VSCROLL | REDRAW_TEXT | EXTEND_LAYOUT;
	}
	if ((htmlPtr->flags & EXTEND_LAYOUT) && htmlPtr->pFirst != 0)
	{
		HtmlLock(htmlPtr);
		HtmlLayout(htmlPtr);
		if (HtmlUnlock(htmlPtr))
			return;
		tkwin = htmlPtr->tkwin;
		htmlPtr->flags &= ~EXTEND_LAYOUT;
		HtmlFormBlocks(htmlPtr);
		HtmlMapControls(htmlPtr);
		if (redoSelection && htmlPtr->selBegin.p && htmlPtr->selEnd.p)
		{
			HtmlUpdateSelection(htmlPtr, 1);
			HtmlUpdateInsert(htmlPtr);
		}
	}
}

int HtmlSeeCmd(htmlPtr, interp, argc, argv)
	HtmlWidget *htmlPtr; /* The Html widget. */
	Tcl_Interp *interp;	/* Current interpreter. */
	int argc; /* Number of arguments. */
	char **argv; /* Argument strings. */
{
	HtmlBlock *blockPtr;
	HtmlIndex index;
	int blockIndex;
	int offset, maxY, height;

	/* Required number of arguments */
	if (argc != 3)
	{
		/* Set the error */
		Tcl_AppendResult(interp, "wrong # args: should be \"",
			argv[0], " see index\"", (char *) NULL);

		/* Failure */
		return TCL_ERROR;
	}

	/* Get the index to scroll into view */
	if (HtmlGetIndex(htmlPtr, argv[2], &index.p, &index.i) != TCL_OK)
	{
		/* Failure */
		return TCL_ERROR;
	}

	/* Make sure the display info is up-to-date */
	HtmlUpdateDisplayInfo(htmlPtr);

	maxY = htmlPtr->maxY;
	height = HtmlUsableHeight(htmlPtr);

	/* Get the display block the index is in */
	HtmlIndexToBlockIndex(htmlPtr, index, &blockPtr, &blockIndex);

	offset = blockPtr->top;
	
	if ((offset > htmlPtr->yOffset) &&
		(offset < htmlPtr->yOffset + htmlPtr->realHeight))
	{
		return TCL_OK;
	}

	offset -= htmlPtr->realHeight / 2;

	if (offset + height > maxY)
	{
		offset = maxY - height;
	}
	if (offset < 0)
	{
		offset = 0;
	}
	
	/* Scroll vertically */
	HtmlVerticalScroll(htmlPtr, offset);

	/* Success */
	return TCL_OK;
}

