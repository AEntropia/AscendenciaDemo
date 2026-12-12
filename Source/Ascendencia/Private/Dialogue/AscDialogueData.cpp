#include "Dialogue/AscDialogueData.h"

const FAscDialogueNode* UAscDialogueData::FindNode(FName Id) const
{
	return Nodes.FindByPredicate([Id](const FAscDialogueNode& Node) { return Node.Id == Id; });
}

bool UAscDialogueData::Validate(FString& Error) const
{
	if (StartNodeId.IsNone() || !FindNode(StartNodeId))
	{
		Error = TEXT("StartNodeId must identify an existing node.");
		return false;
	}
	TSet<FName> Ids;
	for (const FAscDialogueNode& Node : Nodes)
	{
		if (Node.Id.IsNone() || Ids.Contains(Node.Id) || Node.Text.IsEmpty())
		{
			Error = FString::Printf(TEXT("Node '%s' needs a unique, non-empty ID and text."), *Node.Id.ToString());
			return false;
		}
		Ids.Add(Node.Id);
		for (const FAscDialogueChoice& Choice : Node.Choices)
		{
			if (Choice.Text.IsEmpty() || (!Choice.NextNodeId.IsNone() && !FindNode(Choice.NextNodeId)))
			{
				Error = FString::Printf(TEXT("Choice in '%s' needs text and a valid NextNodeId (or None to end)."), *Node.Id.ToString());
				return false;
			}
		}
	}
	Error.Reset();
	return true;
}
