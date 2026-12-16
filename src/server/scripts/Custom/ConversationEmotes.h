#ifndef EMERALD_CONVERSATION_EMOTES_H
#define EMERALD_CONVERSATION_EMOTES_H

/*
 * Emotes des conversations maison.
 *
 * Le client ne joue pas les emotes du BroadcastText (EmoteID1-3 /
 * EmoteDelay1-3) des repliques d'une conversation. On les joue donc cote
 * serveur sur l'acteur de chaque replique, au debut de la replique plus le
 * delai de l'emote. A appeler juste apres Conversation::Start().
 */

#include "Conversation.h"
#include "ConversationDataStore.h"
#include "Creature.h"
#include "DB2Stores.h"

inline void PlayConversationEmotes(Conversation const* conversation)
{
	ConversationTemplate const* conversationTemplate = sConversationDataStore->GetConversationTemplate(conversation->GetEntry());
	if (!conversationTemplate)
		return;

	LocaleConstant locale = conversation->GetPrivateObjectOwnerLocale();
	for (ConversationLineTemplate const* line : conversationTemplate->Lines)
	{
		Milliseconds const* lineStart = conversation->GetLineStartTime(locale, line->Id);
		ConversationLineEntry const* lineEntry = sConversationLineStore.LookupEntry(line->Id);
		Creature* actor = conversation->GetActorCreature(line->ActorIdx);
		if (!lineStart || !lineEntry || !actor)
			continue;

		BroadcastTextEntry const* text = sBroadcastTextStore.LookupEntry(lineEntry->BroadcastTextID);
		if (!text)
			continue;

		for (std::size_t i = 0; i < text->EmoteID.size(); ++i)
		{
			uint32 emote = text->EmoteID[i];
			if (!emote)
				continue;

			// l'evenement appartient a l'acteur : il disparait avec lui
			actor->m_Events.AddEventAtOffset([actor, emote]()
			{
				if (actor->IsAlive())
					actor->HandleEmoteCommand(Emote(emote));
			}, *lineStart + Milliseconds(text->EmoteDelay[i]));
		}
	}
}

#endif // EMERALD_CONVERSATION_EMOTES_H
